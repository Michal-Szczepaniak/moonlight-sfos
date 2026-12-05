#include "session.h"

#include <QtConcurrentRun>
#include <backend/nvcomputer.h>
#include <Limelight.h>
#include <openssl/rand.h>
#include <QtEndian>
#include <QtMath>
#include <cmath>
#include <cstdarg>
#include <cstdio>

Session *Session::s_active = nullptr;

Session::Session(ComputerManager* manager, StreamingPreferences* streamingPreferences, QObject *parent)
    : QObject(parent), _manager(manager), _streamingPreferences(streamingPreferences)
{
    connect(this, &Session::streamStarted, this, [this]() { setStreaming(true); });
    connect(this, &Session::streamStopped, this, [this]() { setStreaming(false); });
    _statsTimer.setInterval(1000);
    connect(&_statsTimer, &QTimer::timeout, this, &Session::updateStats);
    connect(this, &Session::streamStarted, &_wifiPin, [this]() { _wifiPin.setStreaming(true); });
    connect(this, &Session::streamStopped, &_wifiPin, [this]() { _wifiPin.setStreaming(false); });
}

void Session::setCurrentApp(int computerIndex, int appId)
{
    QString name;
    if (computerIndex >= 0 && computerIndex < _manager->getComputerCount()) {
        QReadLocker locker(&_manager->lock());
        for (const NvApp &app : _manager->getComputer(computerIndex)->appList) {
            if (app.id == appId) {
                name = app.name;
                break;
            }
        }
    }

    _appName = name;
    _appId = appId;
    emit appChanged();
}

void Session::setStreaming(bool streaming)
{
    if (_streaming != streaming) {
        _streaming = streaming;
        emit streamingChanged();
    }
}

void Session::requestStop()
{
    emit stopRequested();
}

void Session::startApp(int computerIndex, int appId)
{
    setCurrentApp(computerIndex, appId);
    updateStreamConfig();

    QtConcurrent::run([this](int computerIndex, int appId) {
        NvComputer computer;
        {
            if (computerIndex < 0 || computerIndex >= _manager->getComputerCount()) {
                emit error("Error occured");
                return;
            }

            QReadLocker locker(&_manager->lock());
            if (_manager->getComputer(computerIndex)->activeAddress.isNull()) {
                emit error("Error occured");
                return;
            }

            computer = *_manager->getComputer(computerIndex);
        }
        QNetworkAccessManager nam;

        for (NvApp &app : computer.appList) {
            if (app.id == appId) {
                NvHTTP http(&computer, &nam);

                try {
                    if (computer.currentGameId != 0 && computer.currentGameId != appId) {
                        http.quitApp();
                    }

                    http.startApp(
                        computer.currentGameId == appId ? "resume" : "launch",
                        false,
                        appId,
                        &_streamConfig,
                        false,
                        _streamingPreferences->getPlayAudioOnHost(),
                        0,
                        false,
                        _rtspUrl
                    );

                    _activeComputer = computer;

                    emit sessionStarted();
                } catch (const GfeHttpResponseException &e) {
                    emit error(e.getStatusMessage());
                } catch (const QtNetworkReplyException &e) {
                    emit error(e.getErrorText());
                }
            }
        }
    }, computerIndex, appId);
}

void Session::quitApp(int computerIndex, int appId)
{
    QtConcurrent::run([this](int computerIndex, int appId) {
        NvComputer computer;
        {
            if (computerIndex < 0 || computerIndex >= _manager->getComputerCount()) {
                emit error("Error occured");
                return;
            }

            QReadLocker locker(&_manager->lock());
            if (_manager->getComputer(computerIndex)->activeAddress.isNull()) {
                emit error("Error occured");
                return;
            }

            computer = *_manager->getComputer(computerIndex);
        }
        QNetworkAccessManager nam;

        for (NvApp &app : computer.appList) {
            if (app.id == appId) {
                NvHTTP http(&computer, &nam);

                try {
                    http.quitApp();
                } catch (const GfeHttpResponseException &e) {
                    emit error(e.getStatusMessage());
                } catch (const QtNetworkReplyException &e) {
                    emit error(e.getErrorText());
                }
            }
        }
    }, computerIndex, appId);
}

void Session::updateStreamConfig()
{
    LiInitializeStreamConfiguration(&_streamConfig);

    _streamConfig.width = _streamingPreferences->getWidth();
    _streamConfig.height = _streamingPreferences->getHeight();
    _streamConfig.fps = _streamingPreferences->getFps();
    _streamConfig.bitrate = _streamingPreferences->getBitrateKbps();
    _streamConfig.packetSize = 1392;
    _streamConfig.streamingRemotely = STREAM_CFG_AUTO;
    _streamConfig.audioConfiguration = AUDIO_CONFIGURATION_STEREO;
    _streamConfig.encryptionFlags = ENCFLG_AUDIO;

    switch (_streamingPreferences->getVideoCodec()) {
    case StreamingPreferences::CodecH264:
        _streamConfig.supportedVideoFormats = VIDEO_FORMAT_H264;
        break;
    case StreamingPreferences::CodecHEVC:
        _streamConfig.supportedVideoFormats = VIDEO_FORMAT_H265;
        break;
    default:
        _streamConfig.supportedVideoFormats = VIDEO_FORMAT_H264 | VIDEO_FORMAT_H265;
        break;
    }

    RAND_bytes(reinterpret_cast<unsigned char*>(_streamConfig.remoteInputAesKey), sizeof(_streamConfig.remoteInputAesKey));

    int keyId;
    RAND_bytes(reinterpret_cast<unsigned char*>(&keyId), sizeof(keyId));
    keyId = qToBigEndian(keyId);
    memset(_streamConfig.remoteInputAesIv, 0, sizeof(_streamConfig.remoteInputAesIv));
    memcpy(_streamConfig.remoteInputAesIv, &keyId, sizeof(keyId));
}

void Session::startStream(Player *player)
{
    _player = player;
    _receivedFrames = 0;
    _droppedFrames = 0;
    _receivedBytes = 0;
    _lastFrameNumber = 0;
    _statsTimer.start();

    _connectionFuture = QtConcurrent::run([this]() {
        SERVER_INFORMATION serverInfo;

        QByteArray address = _activeComputer.activeAddress.address().toUtf8();
        QByteArray appVersion = _activeComputer.appVersion.toUtf8();
        QByteArray gfeVersion = _activeComputer.gfeVersion.toUtf8();
        QByteArray rtspUrl = _rtspUrl.toUtf8();

        LiInitializeServerInformation(&serverInfo);
        serverInfo.address = address.constData();
        serverInfo.serverInfoAppVersion = appVersion.constData();
        serverInfo.serverInfoGfeVersion = gfeVersion.constData();
        serverInfo.rtspSessionUrl = rtspUrl.constData();
        serverInfo.serverCodecModeSupport = _activeComputer.serverCodecModeSupport;

        CONNECTION_LISTENER_CALLBACKS connectionCallbacks;
        LiInitializeConnectionCallbacks(&connectionCallbacks);
        connectionCallbacks.connectionStarted = &Session::connectionStarted;
        connectionCallbacks.connectionTerminated = &Session::connectionTerminated;
        connectionCallbacks.stageFailed = &Session::connectionStageFailed;
        connectionCallbacks.logMessage = &Session::connectionLogMessage;
        connectionCallbacks.rumble = &Session::connectionRumble;
        connectionCallbacks.setMotionEventState = &Session::connectionSetMotionEventState;

        DECODER_RENDERER_CALLBACKS decoderCallbacks = {};
        decoderCallbacks.setup = &Session::decoderSetup;
        decoderCallbacks.start = &Session::decoderStart;
        decoderCallbacks.submitDecodeUnit = &Session::decoderSubmitDecodeUnit;
        decoderCallbacks.cleanup = &Session::decoderCleanup;
        AUDIO_RENDERER_CALLBACKS audioCallbacks = {};
        audioCallbacks.init = &Session::audioInit;
        audioCallbacks.start = &Session::audioStart;
        audioCallbacks.decodeAndPlaySample = &Session::audioDecodeAndPlaySample;
        audioCallbacks.cleanup = &Session::audioCleanup;

        s_active = this;

        int err = LiStartConnection(
            &serverInfo,
            &_streamConfig,
            &connectionCallbacks,
            &decoderCallbacks,
            &audioCallbacks,
            nullptr,
            0,
            nullptr,
            0
        );
        qDebug() << "LiStartConnection: " << err;
        if (err != 0) {
            s_active = nullptr;
            emit error(tr("Connection failed (%1)").arg(err));
        }
    });
}

void Session::stopStream()
{
    _statsTimer.stop();
    LiInterruptConnection();
    _connectionFuture.waitForFinished();
    LiStopConnection();
    s_active = nullptr;
    _player = nullptr;
    _wifiPin.setStreaming(false);
    setStreaming(false);
}

void Session::sendMousePosition(int x, int y, int width, int height)
{
    LiSendMousePositionEvent(x, y, width, height);
}

void Session::sendMouseMove(int deltaX, int deltaY)
{
    LiSendMouseMoveEvent(short(qBound(-32768, deltaX, 32767)), short(qBound(-32768, deltaY, 32767)));
}

static int moonlightMouseButton(int qtButton)
{
    switch (qtButton) {
    case Qt::LeftButton:
        return BUTTON_LEFT;
    case Qt::RightButton:
        return BUTTON_RIGHT;
    case Qt::MiddleButton:
        return BUTTON_MIDDLE;
    case Qt::BackButton:
        return BUTTON_X1;
    case Qt::ForwardButton:
        return BUTTON_X2;
    default:
        return 0;
    }
}

void Session::sendMouseButton(int button, bool pressed)
{
    const int moonlightButton = moonlightMouseButton(button);
    if (moonlightButton) {
        LiSendMouseButtonEvent(pressed ? BUTTON_ACTION_PRESS : BUTTON_ACTION_RELEASE, moonlightButton);
    }
}

void Session::sendMouse(const QMouseEvent &event)
{
    const QRectF area = _player->getVideoArea();
    if (area.width() <= 0 || area.height() <= 0) {
        return;
    }

    const QPointF position = _player->mapFromScene(event.localPos());
    const qreal x = qBound<qreal>(0, position.x() - area.x(), area.width());
    const qreal y = qBound<qreal>(0, position.y() - area.y(), area.height());
    LiSendMousePositionEvent(short(x), short(y), short(area.width()), short(area.height()));

    switch (event.type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonDblClick:
        sendMouseButton(event.button(), true);
        break;
    case QEvent::MouseButtonRelease:
        sendMouseButton(event.button(), false);
        break;
    default:
        break;
    }
}

void Session::sendWheel(const QWheelEvent &event)
{
    const QPoint delta = event.angleDelta();
    if (delta.y() != 0) {
        LiSendHighResScrollEvent(short(qBound(-32768, delta.y(), 32767)));
    }
    if (delta.x() != 0) {
        LiSendHighResHScrollEvent(short(qBound(-32768, -delta.x(), 32767)));
    }
}

void Session::sendScroll(int amount)
{
    LiSendHighResScrollEvent(amount);
}

void Session::sendText(const QString &text)
{
    const QByteArray utf8 = text.toUtf8();
    LiSendUtf8TextEvent(utf8.constData(), utf8.size());
}

static short windowsKeyCode(int qtKey)
{
    switch (qtKey) {
    case Qt::Key_Backspace: return 0x08;
    case Qt::Key_Tab: return 0x09;
    case Qt::Key_Return:
    case Qt::Key_Enter: return 0x0D;
    case Qt::Key_Escape: return 0x1B;
    case Qt::Key_PageUp: return 0x21;
    case Qt::Key_PageDown: return 0x22;
    case Qt::Key_End: return 0x23;
    case Qt::Key_Home: return 0x24;
    case Qt::Key_Left: return 0x25;
    case Qt::Key_Up: return 0x26;
    case Qt::Key_Right: return 0x27;
    case Qt::Key_Down: return 0x28;
    case Qt::Key_Delete: return 0x2E;
    default: return 0;
    }
}

void Session::sendKey(int key, bool pressed)
{
    const short keyCode = windowsKeyCode(key);
    if (keyCode == 0) {
        return;
    }

    LiSendKeyboardEvent(keyCode, pressed ? KEY_ACTION_DOWN : KEY_ACTION_UP, 0);
}

void Session::sendTouchDown(int pointId, qreal x, qreal y)
{
    sendTouch(LI_TOUCH_EVENT_DOWN, pointId, x, y);
}

void Session::sendTouchMove(int pointId, qreal x, qreal y)
{
    sendTouch(LI_TOUCH_EVENT_MOVE, pointId, x, y);
}

void Session::sendTouchUp(int pointId, qreal x, qreal y)
{
    sendTouch(LI_TOUCH_EVENT_UP, pointId, x, y);
}

void Session::sendTouchCancelAll()
{
    sendTouch(LI_TOUCH_EVENT_CANCEL_ALL, 0, 0, 0);
}

void Session::sendTouch(int eventType, int pointId, qreal x, qreal y)
{
    LiSendTouchEvent(eventType, pointId, x, y, 1.0f, 0.0f, 0.0f, LI_ROT_UNKNOWN);
}

bool Session::eventFilter(QObject *watched, QEvent *event)
{
    if (s_active != this || !_player) {
        return QObject::eventFilter(watched, event);
    }

    switch (event->type()) {
    case QEvent::TabletPress:
        sendPen(LI_TOUCH_EVENT_DOWN, *static_cast<QTabletEvent *>(event));
        return true;
    case QEvent::TabletMove: {
        const QTabletEvent &tabletEvent = *static_cast<QTabletEvent *>(event);
        sendPen(tabletEvent.pressure() > 0 ? LI_TOUCH_EVENT_MOVE : LI_TOUCH_EVENT_HOVER, tabletEvent);
        return true;
    }
    case QEvent::TabletRelease:
        sendPen(LI_TOUCH_EVENT_UP, *static_cast<QTabletEvent *>(event));
        return true;
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick: {
        const QMouseEvent &mouseEvent = *static_cast<QMouseEvent *>(event);
        if (mouseEvent.source() != Qt::MouseEventNotSynthesized) {
            return QObject::eventFilter(watched, event);
        }
        sendMouse(mouseEvent);
        return true;
    }
    case QEvent::Wheel: {
        const QWheelEvent &wheelEvent = *static_cast<QWheelEvent *>(event);
        if (wheelEvent.source() != Qt::MouseEventNotSynthesized) {
            return QObject::eventFilter(watched, event);
        }
        sendWheel(wheelEvent);
        return true;
    }
    default:
        return QObject::eventFilter(watched, event);
    }
}

void Session::sendPen(int eventType, const QTabletEvent &event)
{
    const QRectF area = _player->getVideoArea();
    if (area.width() <= 0 || area.height() <= 0) {
        return;
    }

    const QPointF position = _player->mapFromScene(event.posF());
    const qreal x = qBound<qreal>(0, (position.x() - area.x()) / area.width(), 1);
    const qreal y = qBound<qreal>(0, (position.y() - area.y()) / area.height(), 1);

    const uint8_t toolType = event.pointerType() == QTabletEvent::Eraser ? LI_TOOL_TYPE_ERASER : LI_TOOL_TYPE_PEN;

    uint8_t penButtons = 0;
    if (event.buttons() & Qt::RightButton) {
        penButtons |= LI_PEN_BUTTON_PRIMARY;
    }
    if (event.buttons() & Qt::MiddleButton) {
        penButtons |= LI_PEN_BUTTON_SECONDARY;
    }

    const qreal tiltFromVertical = qMin<qreal>(90, std::hypot(event.xTilt(), event.yTilt()));
    const qreal tiltDirection = qRadiansToDegrees(qAtan2(event.yTilt(), event.xTilt()));
    const uint16_t rotation = static_cast<uint16_t>(qRound(tiltDirection + 360) % 360);

    LiSendPenEvent(
        eventType,
        toolType,
        penButtons,
        x,
        y,
        event.pressure(),
        0.0f,
        0.0f,
        rotation,
        static_cast<uint8_t>(qRound(tiltFromVertical))
    );
}

void Session::sendControllerArrival(int slot, int activeMask, int type, bool motion)
{
    const uint32_t supportedButtons = A_FLAG | B_FLAG | X_FLAG | Y_FLAG
        | UP_FLAG | DOWN_FLAG | LEFT_FLAG | RIGHT_FLAG
        | LB_FLAG | RB_FLAG | PLAY_FLAG | BACK_FLAG
        | LS_CLK_FLAG | RS_CLK_FLAG | SPECIAL_FLAG;

    uint16_t capabilities = LI_CCAP_ANALOG_TRIGGERS | LI_CCAP_RUMBLE;
    if (motion) {
        capabilities |= LI_CCAP_ACCEL | LI_CCAP_GYRO;
    }

    LiSendControllerArrivalEvent(slot, activeMask, type, supportedButtons, capabilities);
}

void Session::sendControllerMotion(int slot, int motionType, float x, float y, float z)
{
    LiSendControllerMotionEvent(slot, motionType, x, y, z);
}

void Session::sendControllerState(
    int slot,
    int activeMask,
    int buttons,
    unsigned char leftTrigger,
    unsigned char rightTrigger,
    short leftStickX,
    short leftStickY,
    short rightStickX,
    short rightStickY
)
{
    LiSendMultiControllerEvent(
        slot,
        activeMask,
        buttons,
        leftTrigger,
        rightTrigger,
        leftStickX,
        leftStickY,
        rightStickX,
        rightStickY
    );
}

void Session::connectionStarted()
{
    if (s_active) {
        emit s_active->streamStarted();
    }
}

void Session::connectionTerminated(int errorCode)
{
    qDebug() << "Connection terminated:" << errorCode;
    if (s_active) {
        emit s_active->streamStopped();
    }
}

void Session::connectionStageFailed(int stage, int errorCode)
{
    qWarning() << "Stage failed:" << LiGetStageName(stage) << errorCode;
}

void Session::connectionRumble(
    unsigned short controllerNumber,
    unsigned short lowFrequencyMotor,
    unsigned short highFrequencyMotor
)
{
    if (s_active) {
        emit s_active->rumble(controllerNumber, lowFrequencyMotor, highFrequencyMotor);
    }
}

void Session::connectionSetMotionEventState(uint16_t controllerNumber, uint8_t motionType, uint16_t reportRateHz)
{
    if (s_active) {
        emit s_active->motionEventStateChanged(controllerNumber, motionType, reportRateHz);
    }
}

void Session::connectionLogMessage(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
}

int Session::decoderSetup(int videoFormat, int width, int height, int redrawRate, void *context, int decoderFlags)
{
    qDebug() << "Video setup:" << videoFormat << width << height << redrawRate;
    if (!s_active || !s_active->_player->setupVideo(videoFormat & VIDEO_FORMAT_MASK_H265)) {
        return -1;
    }

    s_active->_videoCodec = videoFormat;
    s_active->_videoWidth = width;
    s_active->_videoHeight = height;
    s_active->_videoFps = redrawRate;

    return 0;
}

void Session::decoderStart()
{
    if (s_active) {
        s_active->_player->startVideo();
    }
}

void Session::updateVideoStats(const DECODE_UNIT &decodeUnit)
{
    if (_lastFrameNumber != 0 && decodeUnit.frameNumber > _lastFrameNumber + 1) {
        _droppedFrames += decodeUnit.frameNumber - _lastFrameNumber - 1;
    }
    _lastFrameNumber = decodeUnit.frameNumber;

    _receivedFrames++;
    _receivedBytes += decodeUnit.fullLength;
}

QString Session::getVideoFormat() const
{
    return QStringLiteral("%1 %2x%3 %4 FPS")
        .arg(_videoCodec & VIDEO_FORMAT_MASK_H265 ? "HEVC" : "H.264")
        .arg(_videoWidth)
        .arg(_videoHeight)
        .arg(_videoFps);
}

QString Session::getAudioFormat() const
{
    return QStringLiteral("Opus %1 Hz, %2 ch").arg(_audioSampleRate).arg(_audioChannels);
}

void Session::updateStats()
{
    uint32_t rtt = 0;
    uint32_t rttVariance = 0;
    LiGetEstimatedRttInfo(&rtt, &rttVariance);

    _incomingFps = _receivedFrames.exchange(0);
    _bitrateMbps = _receivedBytes.exchange(0) * 8 / 1000000.0;
    _networkDroppedFrames = _droppedFrames.exchange(0);
    _rtt = rtt;
    _rttVariance = rttVariance;
    _audioPendingMs = LiGetPendingAudioDuration();
    _audioQueuedMs = _player ? _player->queuedAudioMs() : 0;

    emit statsChanged();
}

int Session::decoderSubmitDecodeUnit(PDECODE_UNIT decodeUnit)
{
    if (!s_active) {
        return DR_OK;
    }

    s_active->updateVideoStats(*decodeUnit);

    QByteArray frame;
    frame.reserve(decodeUnit->fullLength);
    for (PLENTRY entry = decodeUnit->bufferList; entry; entry = entry->next) {
        frame.append(entry->data, entry->length);
    }

    s_active->_player->pushFrame(frame);

    return DR_OK;
}

void Session::decoderCleanup()
{
    if (s_active) {
        s_active->_player->stopVideo();
    }
}

int Session::audioInit(
    int audioConfiguration,
    const POPUS_MULTISTREAM_CONFIGURATION opusConfig,
    void *context,
    int audioFlags
)
{
    qDebug() << "Audio init:" << opusConfig->sampleRate << opusConfig->channelCount;
    if (!s_active) {
        return -1;
    }

    const bool audioReady = s_active->_player->setupAudio(
        opusConfig->sampleRate,
        opusConfig->channelCount,
        opusConfig->samplesPerFrame
    );
    if (!audioReady) {
        return -1;
    }

    s_active->_audioSampleRate = opusConfig->sampleRate;
    s_active->_audioChannels = opusConfig->channelCount;

    return 0;
}

void Session::audioStart()
{
    if (s_active) {
        s_active->_player->startAudio();
    }
}

void Session::audioDecodeAndPlaySample(char *sampleData, int sampleLength)
{
    if (s_active) {
        s_active->_player->pushAudioSample(sampleData, sampleLength);
    }
}

void Session::audioCleanup()
{
    if (s_active) {
        s_active->_player->stopAudio();
    }
}
