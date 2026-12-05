#include "computermanager.h"

#include <QtConcurrentRun>
#include <QDebug>
#include <random>
#include <notification.h>

#include <backend/nvcomputer.h>
#include <backend/nvpairingmanager.h>

#define SER_HOSTS "hosts"

ComputerManager::ComputerManager(QObject *parent)
    : QObject(parent)
{
    connect(this, &ComputerManager::saveComputers, this, &ComputerManager::onSaveComputers);

    loadComputers();
}

ComputerManager::~ComputerManager()
{
    _pollFuture.waitForFinished();
}

void ComputerManager::loadComputers()
{
    if (!_computers.isEmpty()) {
        for (NvComputer* computer : _computers) {
            delete computer;
        }
    }

    int hosts = _settings.beginReadArray(SER_HOSTS);

    for (int i = 0; i < hosts; i++) {
        _settings.setArrayIndex(i);
        NvComputer* computer = new NvComputer(_settings);
        _computers.append(computer);
    }
    _settings.endArray();
}

void ComputerManager::addComputer(QString address)
{
    QtConcurrent::run([address, this]() {
        QString serverInfo;

        try {
            NvHTTP http(NvAddress(address, DEFAULT_HTTP_PORT), 0, QSslCertificate(), true);

            serverInfo = http.getServerInfo(NvHTTP::NVLL_VERBOSE);

            NvComputer *computer = new NvComputer(http, serverInfo);
            int index;
            {
                QWriteLocker locker(&_lock);
                _computers.append(computer);
                index = _computers.count() - 1;
            }

            emit computerAdded(index);
        }  catch (QtNetworkReplyException e) {
            emit error(e.getErrorText());
        }  catch (GfeHttpResponseException e) {
            emit error(e.getStatusMessage());
        }
    });
}

void ComputerManager::wake(int index)
{
    NvComputer computer;
    {
        QReadLocker locker(&_lock);
        if (index < 0 || index >= _computers.count()) return;
        computer = *_computers[index];
    }

    QtConcurrent::run([computer]() {
        if (!computer.wake()) {
            qWarning() << "Failed to wake" << computer.name;
        }
    });
}

void ComputerManager::removeComputer(int index)
{
    NvComputer *computer = nullptr;
    {
        QWriteLocker locker(&_lock);
        if (index < 0 || index >= _computers.count()) return;
        computer = _computers.takeAt(index);
    }

    const QString uuid = computer->uuid;
    delete computer;

    emit saveComputers();
    emit computerRemoved(uuid);
}

void ComputerManager::pair(int index)
{
    std::random_device rd;
    QString pin = QString::number(std::uniform_int_distribution<int>(0, 9999)(rd)).rightJustified(4, QLatin1Char('0'));

    Notification notification;
    notification.setAppIcon("moonlight-sfos");
    notification.setAppName("Moonlight SFOS");
    notification.setSummary(tr("Pair using pin: %1").arg(pin));
    notification.publish();

    QtConcurrent::run([index, pin, this]() {
        NvComputer *computer;
        {
            QReadLocker locker(&_lock);
            computer = _computers[index];
        }
        QSslCertificate serverCert;
        NvPairingManager pm(computer);
        switch (pm.pair(computer->appVersion, pin, serverCert)) {
        case NvPairingManager::PAIRED:
        {
            {
                QWriteLocker locker(&_lock);
                computer->serverCert = serverCert;
                computer->pairState = NvComputer::PS_PAIRED;
            }

            emit computerChanged(index);
            emit saveComputers();

            Notification notification;
            notification.setAppIcon("moonlight-sfos");
            notification.setAppName("Moonlight SFOS");
            notification.setSummary(tr("Successfully paired"));
            notification.publish();
        }
            break;
        case NvPairingManager::PIN_WRONG:
            emit error(tr("Wrong PIN"));
            break;
        case NvPairingManager::ALREADY_IN_PROGRESS:
            emit error(tr("Another device is pairing with this host"));
            break;
        default:
            emit error(tr("Pairing failed"));
            break;
        }
    });
}

NvComputer *ComputerManager::getComputer(int index)
{
    return _computers[index];
}

int ComputerManager::getComputerCount()
{
    QReadLocker locker(&_lock);
    return _computers.count();
}

void ComputerManager::pollComputers()
{
    if (!_pollFuture.isFinished()) return;

    _pollFuture = QtConcurrent::run([this]() {
        QNetworkAccessManager nam;

        QVector<NvComputer> snapshots;
        {
            QReadLocker locker(&_lock);
            for (const NvComputer *computer : _computers) {
                snapshots.append(*computer);
            }
        }

        for (NvComputer& computer : snapshots) {
            bool reached = false;
            for (NvAddress& address : computer.uniqueAddresses()) {
                NvHTTP http(address, 0, computer.serverCert, !computer.isNvidiaServerSoftware, &nam);

                QString serverInfo;
                try {
                    serverInfo = http.getServerInfo(NvHTTP::NvLogLevel::NVLL_NONE, true);
                } catch (...) {
                    continue;
                }

                NvComputer newState(http, serverInfo);
                if (computer.uuid != newState.uuid) {
                    qInfo() << "Found unexpected PC" << newState.name << "looking for" << computer.name;
                    continue;
                }

                bool changed = false;
                int index = -1;
                {
                    QWriteLocker locker(&_lock);
                    for (int i = 0; i < _computers.count(); i++) {
                        if (_computers[i]->uuid == computer.uuid) {
                            changed = _computers[i]->update(newState);
                            index = i;
                            break;
                        }
                    }
                }

                if (changed && index >= 0) {
                    emit computerChanged(index);
                }

                reached = true;
                break;
            }

            if (!reached) {
                markOffline(computer.uuid);
            }
        }
    });
}

void ComputerManager::markOffline(const QString &uuid)
{
    int index = -1;
    {
        QWriteLocker locker(&_lock);
        for (int i = 0; i < _computers.count(); i++) {
            NvComputer *computer = _computers[i];
            if (computer->uuid != uuid) {
                continue;
            }

            QWriteLocker computerLocker(&computer->lock);
            if (computer->state != NvComputer::CS_OFFLINE) {
                computer->state = NvComputer::CS_OFFLINE;
                index = i;
            }
            break;
        }
    }

    if (index >= 0) {
        emit computerChanged(index);
    }
}

void ComputerManager::fetchApps(int index)
{
    QtConcurrent::run([this](int index) {

        QNetworkAccessManager nam;
        NvComputer computer;
        {
            QReadLocker locker(&_lock);

            if (index < 0 || index >= _computers.count()) return;
            if (_computers[index]->activeAddress.isNull()) return;

            computer = *_computers[index];
        }

        QVector<NvApp> appList;

        NvHTTP http(&computer, &nam);
        try {
            appList = http.getAppList();
            if (appList.isEmpty()) {
                return;
            }
        } catch (...) {
            return;
        }

        QWriteLocker locker(&_lock);
        bool changed = _computers[index]->updateAppList(appList);
        if (changed) {
            emit computerChanged(index);
        }
    }, index);
}

void ComputerManager::onSaveComputers()
{
    QReadLocker locker(&_lock);

    _settings.remove(SER_HOSTS);
    _settings.beginWriteArray(SER_HOSTS);
    int i = 0;
    for (const NvComputer* comp : std::as_const(_computers)) {
        if (comp->pairState != NvComputer::PS_PAIRED) continue;

        _settings.setArrayIndex(i++);
        comp->serialize(_settings, false);
    }
    _settings.endArray();
}
