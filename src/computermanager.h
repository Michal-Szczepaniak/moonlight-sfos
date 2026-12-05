#pragma once

#include <QFuture>
#include <QObject>
#include <QReadWriteLock>
#include <QTimer>

#include <backend/nvhttp.h>

class ComputerManager : public QObject
{
    Q_OBJECT

public:
    explicit ComputerManager(QObject *parent = nullptr);
    ~ComputerManager();

    void loadComputers();
    void addComputer(QString address);
    void pair(int index);
    void wake(int index);
    void removeComputer(int index);
    NvComputer* getComputer(int index);
    int getComputerCount();
    void pollComputers();
    void fetchApps(int index);

    QReadWriteLock &lock() { return _lock; }

signals:
    void computerAdded(int index);
    void computerChanged(int index);
    void computerRemoved(const QString &uuid);
    void error(QString);
    void saveComputers();

private slots:
    void onSaveComputers();

private:
    void markOffline(const QString &uuid);

    QReadWriteLock _lock;
    QSettings _settings;
    QVector<NvComputer*> _computers;
    QTimer _computerUpdateTimer;
    QFuture<void> _pollFuture;
};
