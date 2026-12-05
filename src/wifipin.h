#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

class WifiPin : public QObject
{
    Q_OBJECT

public:
    explicit WifiPin(QObject *parent = nullptr);
    ~WifiPin() override;

    void setStreaming(bool streaming);

    static void unpinStale();

private:
    static QString helperPath();
    void update();
    void hold();
    void release();
    void sendHeartbeat();

    QProcess _process;
    QTimer _heartbeat;
    bool _streaming = false;
};
