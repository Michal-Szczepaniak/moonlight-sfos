#pragma once

#include "computermanager.h"

#include <QAbstractListModel>

class AppModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int computerIndex READ getComputerIndex WRITE setComputerIndex NOTIFY computerIndexChanged)

public:
    explicit AppModel(ComputerManager* manager, QObject *parent = nullptr);

    enum AppRoles {
        NameRole = Qt::UserRole + 1,
        RunningRole,
        IdRole,
    };

    int getComputerIndex() const;
    void setComputerIndex(int computerIndex);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

private:
    void getApps();

signals:
    void computerIndexChanged(int computerIndex);

protected slots:
    void onComputerChanged(int index);

private:
    ComputerManager* _manager;
    QVector<NvApp> _apps;
    int _computerIndex = -1;
};
