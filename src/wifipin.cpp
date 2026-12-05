#include "wifipin.h"

#include <QDebug>
#include <QFileInfo>
#include <QGuiApplication>

static const int heartbeatIntervalMs = 2000;
static const int releaseTimeoutMs = 3000;

WifiPin::WifiPin(QObject *parent)
    : QObject(parent)
{
    _process.setProcessChannelMode(QProcess::ForwardedChannels);
    _heartbeat.setInterval(heartbeatIntervalMs);
    connect(&_heartbeat, &QTimer::timeout, this, &WifiPin::sendHeartbeat);
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, &WifiPin::update);
    connect(
        &_process,
        static_cast<void (QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
        &_heartbeat,
        &QTimer::stop
    );
}

WifiPin::~WifiPin()
{
    release();
    _process.waitForFinished(releaseTimeoutMs);
}

void WifiPin::setStreaming(bool streaming)
{
    _streaming = streaming;
    update();
}

void WifiPin::update()
{
    const bool active = QGuiApplication::applicationState() == Qt::ApplicationActive;
    if (_streaming && active) {
        hold();
    } else {
        release();
    }
}

QString WifiPin::helperPath()
{
    return QGuiApplication::applicationDirPath() + QStringLiteral("/../libexec/moonlight-sfos/wifi-pin");
}

void WifiPin::hold()
{
    if (_heartbeat.isActive()) {
        return;
    }
    if (_process.state() != QProcess::NotRunning) {
        _process.waitForFinished(releaseTimeoutMs);
    }

    const QString helper = helperPath();
    if (!QFileInfo::exists(helper)) {
        qWarning() << "wifi-pin helper not found:" << helper;
        return;
    }

    _process.start(helper, {QStringLiteral("hold")});
    _heartbeat.start();
}

void WifiPin::release()
{
    _heartbeat.stop();
    if (_process.state() != QProcess::NotRunning) {
        _process.closeWriteChannel();
    }
}

void WifiPin::unpinStale()
{
    const QString helper = helperPath();
    if (QFileInfo::exists(helper)) {
        QProcess::startDetached(helper, {QStringLiteral("unpin")});
    }
}

void WifiPin::sendHeartbeat()
{
    if (_process.state() == QProcess::Running) {
        _process.write("\n", 1);
    }
}
