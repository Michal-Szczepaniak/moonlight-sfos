#pragma once

#include <QObject>
#include <QSettings>

class StreamingPreferences : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int width READ getWidth WRITE setWidth NOTIFY widthChanged)
    Q_PROPERTY(int height READ getHeight WRITE setHeight NOTIFY heightChanged)
    Q_PROPERTY(int fps READ getFps WRITE setFps NOTIFY fpsChanged)
    Q_PROPERTY(int bitrateKbps READ getBitrateKbps WRITE setBitrateKbps NOTIFY bitrateKbpsChanged)
    Q_PROPERTY(VideoCodec videoCodec READ getVideoCodec WRITE setVideoCodec NOTIFY videoCodecChanged)
    Q_PROPERTY(bool playAudioOnHost READ getPlayAudioOnHost WRITE setPlayAudioOnHost NOTIFY playAudioOnHostChanged)
    Q_PROPERTY(bool showStats READ getShowStats WRITE setShowStats NOTIFY showStatsChanged)
    Q_PROPERTY(bool touchPassthrough READ getTouchPassthrough WRITE setTouchPassthrough NOTIFY touchPassthroughChanged)
    Q_PROPERTY(bool trackpadMode READ getTrackpadMode WRITE setTrackpadMode NOTIFY trackpadModeChanged)
    Q_PROPERTY(bool phoneRumble READ getPhoneRumble WRITE setPhoneRumble NOTIFY phoneRumbleChanged)
    Q_PROPERTY(bool phoneMotion READ getPhoneMotion WRITE setPhoneMotion NOTIFY phoneMotionChanged)

public:
    enum VideoCodec {
        CodecAuto,
        CodecH264,
        CodecHEVC,
    };
    Q_ENUM(VideoCodec)

    explicit StreamingPreferences(QObject *parent = nullptr);

    Q_INVOKABLE static int defaultBitrate(int width, int height, int fps);

    int getWidth() const;
    int getHeight() const;
    int getFps() const;
    int getBitrateKbps() const;
    VideoCodec getVideoCodec() const;
    bool getPlayAudioOnHost() const;
    bool getShowStats() const;
    bool getTouchPassthrough() const;
    bool getTrackpadMode() const;
    bool getPhoneRumble() const;
    bool getPhoneMotion() const;

    void setWidth(int width);
    void setHeight(int height);
    void setFps(int fps);
    void setBitrateKbps(int bitrateKbps);
    void setVideoCodec(VideoCodec videoCodec);
    void setPlayAudioOnHost(bool playAudioOnHost);
    void setShowStats(bool showStats);
    void setTouchPassthrough(bool touchPassthrough);
    void setTrackpadMode(bool trackpadMode);
    void setPhoneRumble(bool phoneRumble);
    void setPhoneMotion(bool phoneMotion);

signals:
    void widthChanged();
    void heightChanged();
    void fpsChanged();
    void bitrateKbpsChanged();
    void videoCodecChanged();
    void playAudioOnHostChanged();
    void showStatsChanged();
    void touchPassthroughChanged();
    void trackpadModeChanged();
    void phoneRumbleChanged();
    void phoneMotionChanged();

private:
    bool store(const char *key, const QVariant &value);

    QSettings _settings;
};
