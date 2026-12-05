#include "boxartmanager.h"

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QNetworkAccessManager>
#include <QStandardPaths>
#include <QtConcurrentRun>

#include <backend/nvcomputer.h>
#include <backend/nvhttp.h>

#include "computermanager.h"

static const int maxConcurrentFetches = 4;

BoxArtManager::BoxArtManager(ComputerManager *manager, QObject *parent)
    : QObject(parent), _manager(manager)
{
    _pool.setMaxThreadCount(maxConcurrentFetches);
    connect(this, &BoxArtManager::boxArtLoadComplete, this, &BoxArtManager::onBoxArtLoadComplete);
    connect(_manager, &ComputerManager::computerRemoved, this, &BoxArtManager::onComputerRemoved);
}

BoxArtManager::~BoxArtManager()
{
    _pool.waitForDone();
}

QString BoxArtManager::cacheDirectory(const QString &computerUuid)
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/boxart/") + computerUuid;
}

QString BoxArtManager::cachePath(const QString &computerUuid, int appId)
{
    return cacheDirectory(computerUuid) + QLatin1Char('/') + QString::number(appId) + QStringLiteral(".png");
}

void BoxArtManager::onComputerRemoved(const QString &computerUuid)
{
    if (!computerUuid.isEmpty()) {
        QDir(cacheDirectory(computerUuid)).removeRecursively();
    }
}

QString BoxArtManager::pendingKey(const QString &computerUuid, int appId)
{
    return computerUuid + QLatin1Char('/') + QString::number(appId);
}

QUrl BoxArtManager::loadBoxArt(int computerIndex, const QString &computerUuid, int appId)
{
    if (computerUuid.isEmpty()) {
        return QUrl();
    }

    const QString path = cachePath(computerUuid, appId);
    if (QFileInfo::exists(path)) {
        return QUrl::fromLocalFile(path);
    }

    fetch(computerIndex, computerUuid, appId);
    return QUrl();
}

void BoxArtManager::fetch(int computerIndex, const QString &computerUuid, int appId)
{
    const QString key = pendingKey(computerUuid, appId);
    if (_pending.contains(key) || computerIndex < 0 || computerIndex >= _manager->getComputerCount()) {
        return;
    }

    NvComputer computer;
    {
        QReadLocker locker(&_manager->lock());
        NvComputer *source = _manager->getComputer(computerIndex);
        if (source->uuid != computerUuid || source->activeAddress.isNull()) {
            return;
        }
        computer = *source;
    }

    _pending.insert(key);
    QtConcurrent::run(&_pool, [this, computer, computerUuid, appId]() mutable {
        QNetworkAccessManager nam;
        NvHTTP http(&computer, &nam);

        QImage image;
        try {
            image = http.getBoxArt(appId);
        } catch (...) {
        }

        const QString path = cachePath(computerUuid, appId);
        const bool saved = !image.isNull()
            && QDir().mkpath(QFileInfo(path).path())
            && image.save(path, "PNG");

        emit boxArtLoadComplete(computerUuid, appId, saved ? QUrl::fromLocalFile(path) : QUrl());
    });
}

void BoxArtManager::onBoxArtLoadComplete(const QString &computerUuid, int appId)
{
    _pending.remove(pendingKey(computerUuid, appId));
}
