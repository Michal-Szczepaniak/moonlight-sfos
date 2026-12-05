#pragma once

#include "boxartmanager.h"
#include "computermanager.h"

#include <QAbstractListModel>

class AppModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int computerIndex READ getComputerIndex WRITE setComputerIndex NOTIFY computerIndexChanged)
    Q_PROPERTY(bool computerOffline READ isComputerOffline NOTIFY computerOfflineChanged)

public:
    explicit AppModel(ComputerManager* manager, BoxArtManager* boxArtManager, QObject *parent = nullptr);

    enum AppRoles {
        NameRole = Qt::UserRole + 1,
        RunningRole,
        IdRole,
        BoxArtRole,
    };

    int getComputerIndex() const;
    void setComputerIndex(int computerIndex);
    bool isComputerOffline() const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE QUrl boxArt(int appId) const;

private:
    void getApps();

signals:
    void computerIndexChanged(int computerIndex);
    void computerOfflineChanged();

protected slots:
    void onComputerChanged(int index);
    void onBoxArtLoadComplete(const QString &computerUuid, int appId, const QUrl &url);

private:
    ComputerManager* _manager;
    BoxArtManager* _boxArtManager;
    QVector<NvApp> _apps;
    QString _computerUuid;
    bool _computerOffline = false;
    int _computerIndex = -1;
};
