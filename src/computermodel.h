#pragma once

#include <QAbstractListModel>

#include "computermanager.h"

class ComputerModel : public QAbstractListModel
{
    Q_OBJECT

public:
    explicit ComputerModel(ComputerManager* manager, QObject *parent = nullptr);

    enum ComputerRoles {
        NameRole = Qt::UserRole + 1,
        IndexRole,
        PairedRole,
        AddressRole,
        StatusRole,
        CanWakeRole,
    };

    enum ComputerStatus {
        StatusUnknown,
        StatusOnline,
        StatusOffline,
    };
    Q_ENUM(ComputerStatus)


    enum PairStatus {
        PairStatusUnknown,
        PairStatusPaired,
        PairStatusNotPaired,
    };
    Q_ENUM(PairStatus)

    Q_INVOKABLE void addComputer(QString address);
    Q_INVOKABLE void pair(int index);
    Q_INVOKABLE void wake(int index);
    Q_INVOKABLE void removeComputer(int index);
    Q_INVOKABLE void pollComputers();

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

protected slots:
    void onComputerAdded(int index);
    void onComputerChanged(int index);

private:
    ComputerManager* _manager;
};
