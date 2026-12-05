#pragma once

#include <QFuture>
#include <QMouseEvent>
#include <QObject>
#include <QTabletEvent>
#include <QTimer>
#include <QWheelEvent>
#include <atomic>

#include <backend/nvcomputer.h>

#include "computermanager.h"
#include "player.h"
#include "streamingpreferences.h"
#include "wifipin.h"

class Session : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString videoFormat READ getVideoFormat NOTIFY statsChanged)
    Q_PROPERTY(QString audioFormat READ getAudioFormat NOTIFY statsChanged)
    Q_PROPERTY(int incomingFps READ getIncomingFps NOTIFY statsChanged)
    Q_PROPERTY(double bitrateMbps READ getBitrateMbps NOTIFY statsChanged)
    Q_PROPERTY(int networkDroppedFrames READ getNetworkDroppedFrames NOTIFY statsChanged)
    Q_PROPERTY(int rtt READ getRtt NOTIFY statsChanged)
    Q_PROPERTY(int rttVariance READ getRttVariance NOTIFY statsChanged)
    Q_PROPERTY(int audioPendingMs READ getAudioPendingMs NOTIFY statsChanged)
    Q_PROPERTY(int audioQueuedMs READ getAudioQueuedMs NOTIFY statsChanged)
    Q_PROPERTY(QString appName READ getAppName NOTIFY appChanged)
    Q_PROPERTY(int appId READ getAppId NOTIFY appChanged)
    Q_PROPERTY(bool streaming READ isStreaming NOTIFY streamingChanged)

public:
    explicit Session(ComputerManager* manager, StreamingPreferences* streamingPreferences, QObject *parent = nullptr);

    Q_INVOKABLE void startApp(int computerIndex, int appId);
    Q_INVOKABLE void quitApp(int computerIndex, int appId);
    Q_INVOKABLE void startStream(Player *player);
    Q_INVOKABLE void stopStream();
    Q_INVOKABLE void requestStop();
    Q_INVOKABLE void sendMousePosition(int x, int y, int width, int height);
    Q_INVOKABLE void sendMouseMove(int deltaX, int deltaY);
    Q_INVOKABLE void sendMouseButton(int button, bool pressed);
    Q_INVOKABLE void sendScroll(int amount);
    Q_INVOKABLE void sendText(const QString &text);
    Q_INVOKABLE void sendKey(int key, bool pressed);
    Q_INVOKABLE void sendTouchDown(int pointId, qreal x, qreal y);
    Q_INVOKABLE void sendTouchMove(int pointId, qreal x, qreal y);
    Q_INVOKABLE void sendTouchUp(int pointId, qreal x, qreal y);
    Q_INVOKABLE void sendTouchCancelAll();

    bool eventFilter(QObject *watched, QEvent *event) override;

    void sendControllerArrival(int slot, int activeMask, int type, bool motion);
    void sendControllerMotion(int slot, int motionType, float x, float y, float z);
    void sendControllerState(
        int slot,
        int activeMask,
        int buttons,
        unsigned char leftTrigger,
        unsigned char rightTrigger,
        short leftStickX,
        short leftStickY,
        short rightStickX,
        short rightStickY
    );

    QString getVideoFormat() const;
    QString getAudioFormat() const;
    int getIncomingFps() const { return _incomingFps; }
    double getBitrateMbps() const { return _bitrateMbps; }
    int getNetworkDroppedFrames() const { return _networkDroppedFrames; }
    int getRtt() const { return _rtt; }
    int getRttVariance() const { return _rttVariance; }
    int getAudioPendingMs() const { return _audioPendingMs; }
    int getAudioQueuedMs() const { return _audioQueuedMs; }
    QString getAppName() const { return _appName; }
    int getAppId() const { return _appId; }
    bool isStreaming() const { return _streaming; }

private:
    void updateStreamConfig();
    void updateVideoStats(const DECODE_UNIT &decodeUnit);
    void updateStats();
    void sendTouch(int eventType, int pointId, qreal x, qreal y);
    void sendPen(int eventType, const QTabletEvent &event);

    static void connectionStarted();
    static void connectionTerminated(int errorCode);
    static void connectionStageFailed(int stage, int errorCode);
    static void connectionLogMessage(const char *format, ...);
    static void connectionRumble(
        unsigned short controllerNumber,
        unsigned short lowFrequencyMotor,
        unsigned short highFrequencyMotor
    );
    static void connectionSetMotionEventState(uint16_t controllerNumber, uint8_t motionType, uint16_t reportRateHz);
    static int decoderSetup(int videoFormat, int width, int height, int redrawRate, void *context, int decoderFlags);
    static void decoderStart();
    static int decoderSubmitDecodeUnit(PDECODE_UNIT decodeUnit);
    static void decoderCleanup();
    static int audioInit(
        int audioConfiguration,
        const POPUS_MULTISTREAM_CONFIGURATION opusConfig,
        void *context,
        int audioFlags
    );
    static void audioStart();
    static void audioDecodeAndPlaySample(char *sampleData, int sampleLength);
    static void audioCleanup();

    static Session *s_active;

signals:
    void sessionStarted();
    void streamStarted();
    void streamStopped();
    void error(QString message);
    void statsChanged();
    void rumble(int slot, int lowFrequency, int highFrequency);
    void motionEventStateChanged(int slot, int motionType, int reportRateHz);
    void appChanged();
    void streamingChanged();
    void stopRequested();

private:
    void setCurrentApp(int computerIndex, int appId);
    void setStreaming(bool streaming);
    void sendMouse(const QMouseEvent &event);
    void sendWheel(const QWheelEvent &event);

    ComputerManager* _manager;
    QString _appName;
    int _appId = 0;
    bool _streaming = false;
    StreamingPreferences* _streamingPreferences;
    STREAM_CONFIGURATION _streamConfig;
    QString _rtspUrl;
    NvComputer _activeComputer;
    Player *_player = nullptr;
    QFuture<void> _connectionFuture;
    std::atomic<int> _receivedFrames{0};
    std::atomic<int> _droppedFrames{0};
    std::atomic<int> _receivedBytes{0};
    int _lastFrameNumber = 0;
    QTimer _statsTimer;
    WifiPin _wifiPin;
    std::atomic<int> _videoCodec{0};
    std::atomic<int> _videoWidth{0};
    std::atomic<int> _videoHeight{0};
    std::atomic<int> _videoFps{0};
    std::atomic<int> _audioSampleRate{0};
    std::atomic<int> _audioChannels{0};
    int _incomingFps = 0;
    double _bitrateMbps = 0;
    int _networkDroppedFrames = 0;
    int _rtt = 0;
    int _rttVariance = 0;
    int _audioPendingMs = 0;
    int _audioQueuedMs = 0;
};
