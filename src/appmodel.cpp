#include "appmodel.h"

#include <backend/nvcomputer.h>

AppModel::AppModel(ComputerManager* manager, QObject *parent)
    : QAbstractListModel(parent), _manager(manager)
{
    connect(_manager, &ComputerManager::computerChanged, this, &AppModel::onComputerChanged);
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
    case RunningRole:
    {
        QReadLocker locker(&_manager->lock());
        NvComputer *computer = _manager->getComputer(_computerIndex);

        return computer->currentGameId == app.id;
    }
    }

    return QVariant();
}

QHash<int, QByteArray> AppModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[NameRole] = "name";
    roles[RunningRole] = "running";
    roles[IdRole] = "appId";
    return roles;
}

void AppModel::getApps()
{
    QReadLocker locker(&_manager->lock());

    beginResetModel();

    NvComputer *computer = _manager->getComputer(_computerIndex);
    _apps = computer->appList;

    endResetModel();
}

void AppModel::onComputerChanged(int index)
{
    if (index != _computerIndex) return;

    getApps();
}
