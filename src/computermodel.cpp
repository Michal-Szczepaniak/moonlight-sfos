#include "computermodel.h"

#include <backend/nvcomputer.h>

ComputerModel::ComputerModel(ComputerManager* manager, QObject *parent)
    : QAbstractListModel(parent), _manager(manager)
{
    connect(_manager, &ComputerManager::computerAdded, this, &ComputerModel::onComputerAdded);
    connect(_manager, &ComputerManager::computerChanged, this, &ComputerModel::onComputerChanged);
}

void ComputerModel::addComputer(QString address)
{
    _manager->addComputer(address);
}

void ComputerModel::pair(int index)
{
    _manager->pair(index);
}

void ComputerModel::wake(int index)
{
    _manager->wake(index);
}

void ComputerModel::removeComputer(int index)
{
    if (index < 0 || index >= rowCount()) return;

    beginRemoveRows(QModelIndex(), index, index);
    _manager->removeComputer(index);
    endRemoveRows();
}

void ComputerModel::pollComputers()
{
    _manager->pollComputers();
}

int ComputerModel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)
    return _manager->getComputerCount();
}

QVariant ComputerModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= rowCount()) {
        return QVariant();
    }

    QReadLocker locker(&_manager->lock());
    NvComputer *computer = _manager->getComputer(index.row());
    switch (role) {
    case NameRole:
        return computer->name;
    case IndexRole:
        return index.row();
    case PairedRole:
        switch (computer->pairState) {
        case NvComputer::PS_PAIRED:
            return PairStatusPaired;
        case NvComputer::PS_NOT_PAIRED:
            return PairStatusNotPaired;
        default:
            return PairStatusUnknown;
        }
    case AddressRole:
        return computer->activeAddress.address();
    case CanWakeRole:
        return !computer->macAddress.isEmpty();
    case StatusRole:
        switch (computer->state) {
        case NvComputer::CS_ONLINE:
            return StatusOnline;
        case NvComputer::CS_OFFLINE:
            return StatusOffline;
        default:
            return StatusUnknown;
        }
    }

    return QVariant();
}

QHash<int, QByteArray> ComputerModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[IndexRole] = "index";
    roles[PairedRole] = "paired";
    roles[AddressRole] = "address";
    roles[StatusRole] = "status";
    roles[CanWakeRole] = "canWake";
    return roles;
}

void ComputerModel::onComputerAdded(int index)
{
    qDebug() << "computer added";
    beginInsertRows(QModelIndex(), index, index);
    endInsertRows();
}

void ComputerModel::onComputerChanged(int index)
{
    qDebug() << "computer changed";
    emit dataChanged(createIndex(index, 0), createIndex(index, 0), {});
}
