#include "appmodel.h"

#include <backend/nvcomputer.h>

AppModel::AppModel(ComputerManager* manager, BoxArtManager* boxArtManager, QObject *parent)
    : QAbstractListModel(parent), _manager(manager), _boxArtManager(boxArtManager)
{
    connect(_manager, &ComputerManager::computerChanged, this, &AppModel::onComputerChanged);
    connect(_boxArtManager, &BoxArtManager::boxArtLoadComplete, this, &AppModel::onBoxArtLoadComplete);
}

int AppModel::getComputerIndex() const
{
    return _computerIndex;
}

void AppModel::setComputerIndex(int computerIndex)
{
    _computerIndex = computerIndex;

    _manager->fetchApps(computerIndex);

    getApps();

    emit computerIndexChanged(_computerIndex);
}

bool AppModel::isComputerOffline() const
{
    return _computerOffline;
}

int AppModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return _apps.count();
}

QVariant AppModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= rowCount()) {
        return QVariant();
    }

    const NvApp &app = _apps[index.row()];
    switch (role) {
    case NameRole:
        return app.name;
    case IdRole:
        return app.id;
    case BoxArtRole:
        return _boxArtManager->loadBoxArt(_computerIndex, _computerUuid, app.id);
    case RunningRole:
    {
        QReadLocker locker(&_manager->lock());
        NvComputer *computer = _manager->getComputer(_computerIndex);

        return computer->currentGameId == app.id;
    }
    }

    return QVariant();
}

QUrl AppModel::boxArt(int appId) const
{
    return _boxArtManager->loadBoxArt(_computerIndex, _computerUuid, appId);
}

QHash<int, QByteArray> AppModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[RunningRole] = "running";
    roles[IdRole] = "appId";
    roles[BoxArtRole] = "boxArt";
    return roles;
}

void AppModel::getApps()
{
    QVector<NvApp> apps;
    QString computerUuid;
    bool computerOffline = false;
    {
        QReadLocker locker(&_manager->lock());
        NvComputer *computer = _manager->getComputer(_computerIndex);
        apps = computer->appList;
        computerUuid = computer->uuid;
        computerOffline = computer->state == NvComputer::CS_OFFLINE;
    }

    beginResetModel();
    _apps = apps;
    _computerUuid = computerUuid;
    endResetModel();

    if (computerOffline != _computerOffline) {
        _computerOffline = computerOffline;
        emit computerOfflineChanged();
    }
}

void AppModel::onBoxArtLoadComplete(const QString &computerUuid, int appId, const QUrl &url)
{
    if (url.isEmpty() || computerUuid != _computerUuid) {
        return;
    }

    for (int row = 0; row < _apps.count(); ++row) {
        if (_apps[row].id == appId) {
            const QModelIndex changed = index(row);
            emit dataChanged(changed, changed, {BoxArtRole});
            return;
        }
    }
}

void AppModel::onComputerChanged(int index)
{
    if (index != _computerIndex) return;

    getApps();
}
