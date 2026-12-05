#pragma once

#include <QObject>
#include <QSet>
#include <QThreadPool>
#include <QUrl>

class ComputerManager;

class BoxArtManager : public QObject
{
    Q_OBJECT

public:
    explicit BoxArtManager(ComputerManager *manager, QObject *parent = nullptr);
    ~BoxArtManager() override;

    QUrl loadBoxArt(int computerIndex, const QString &computerUuid, int appId);

signals:
    void boxArtLoadComplete(const QString &computerUuid, int appId, const QUrl &url);

private slots:
    void onBoxArtLoadComplete(const QString &computerUuid, int appId);
    void onComputerRemoved(const QString &computerUuid);

private:
    static QString cacheDirectory(const QString &computerUuid);
    static QString cachePath(const QString &computerUuid, int appId);
    static QString pendingKey(const QString &computerUuid, int appId);
    void fetch(int computerIndex, const QString &computerUuid, int appId);

    ComputerManager *_manager;
    QThreadPool _pool;
    QSet<QString> _pending;
};
