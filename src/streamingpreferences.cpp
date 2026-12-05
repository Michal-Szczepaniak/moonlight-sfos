#include "streamingpreferences.h"

#include <QtMath>

#define SER_WIDTH "streaming/width"
#define SER_HEIGHT "streaming/height"
#define SER_FPS "streaming/fps"
#define SER_BITRATE "streaming/bitrateKbps"
#define SER_CODEC "streaming/videoCodec"
#define SER_HOSTAUDIO "streaming/playAudioOnHost"
#define SER_SHOWSTATS "streaming/showStats"
#define SER_TOUCHPASSTHROUGH "streaming/touchPassthrough"
#define SER_TRACKPADMODE "streaming/trackpadMode"
#define SER_PHONERUMBLE "streaming/phoneRumble"
#define SER_PHONEMOTION "streaming/phoneMotion"

#define DEFAULT_WIDTH 1280
#define DEFAULT_HEIGHT 720
#define DEFAULT_FPS 60

StreamingPreferences::StreamingPreferences(QObject *parent)
    : QObject(parent)
{
}

int StreamingPreferences::defaultBitrate(int width, int height, int fps)
{
    static const struct { int pixels; double mbps; } table[] = {
        { 640 * 360, 1 },
        { 854 * 480, 2 },
        { 1280 * 720, 5 },
        { 1920 * 1080, 10 },
        { 2560 * 1440, 20 },
        { 3840 * 2160, 40 },
    };
    const int count = sizeof(table) / sizeof(table[0]);

    const int pixels = width * height;
    double mbps = table[count - 1].mbps;
    if (pixels <= table[0].pixels) {
        mbps = table[0].mbps;
    } else {
        for (int i = 1; i < count; i++) {
            if (pixels <= table[i].pixels) {
                const double t = double(pixels - table[i - 1].pixels) / (table[i].pixels - table[i - 1].pixels);
                mbps = table[i - 1].mbps + t * (table[i].mbps - table[i - 1].mbps);
                break;
            }
        }
    }

    const double frameRateFactor = (fps <= 60 ? fps : qSqrt(fps / 60.0) * 60.0) / 30.0;
    return qRound(mbps * frameRateFactor * 1000);
}

int StreamingPreferences::getWidth() const
{
    return _settings.value(SER_WIDTH, DEFAULT_WIDTH).toInt();
}

int StreamingPreferences::getHeight() const
{
    return _settings.value(SER_HEIGHT, DEFAULT_HEIGHT).toInt();
}

int StreamingPreferences::getFps() const
{
    return _settings.value(SER_FPS, DEFAULT_FPS).toInt();
}

int StreamingPreferences::getBitrateKbps() const
{
    return _settings.value(SER_BITRATE, defaultBitrate(DEFAULT_WIDTH, DEFAULT_HEIGHT, DEFAULT_FPS)).toInt();
}

StreamingPreferences::VideoCodec StreamingPreferences::getVideoCodec() const
{
    return static_cast<VideoCodec>(_settings.value(SER_CODEC, CodecAuto).toInt());
}

bool StreamingPreferences::getPlayAudioOnHost() const
{
    return _settings.value(SER_HOSTAUDIO, false).toBool();
}

bool StreamingPreferences::getShowStats() const
{
    return _settings.value(SER_SHOWSTATS, false).toBool();
}

bool StreamingPreferences::getTouchPassthrough() const
{
    return _settings.value(SER_TOUCHPASSTHROUGH, false).toBool();
}

bool StreamingPreferences::getTrackpadMode() const
{
    return _settings.value(SER_TRACKPADMODE, false).toBool();
}

bool StreamingPreferences::getPhoneRumble() const
{
    return _settings.value(SER_PHONERUMBLE, false).toBool();
}

bool StreamingPreferences::getPhoneMotion() const
{
    return _settings.value(SER_PHONEMOTION, false).toBool();
}

void StreamingPreferences::setWidth(int width)
{
    if (store(SER_WIDTH, width)) emit widthChanged();
}

void StreamingPreferences::setHeight(int height)
{
    if (store(SER_HEIGHT, height)) emit heightChanged();
}

void StreamingPreferences::setFps(int fps)
{
    if (store(SER_FPS, fps)) emit fpsChanged();
}

void StreamingPreferences::setBitrateKbps(int bitrateKbps)
{
    if (store(SER_BITRATE, bitrateKbps)) emit bitrateKbpsChanged();
}

void StreamingPreferences::setVideoCodec(VideoCodec videoCodec)
{
    if (store(SER_CODEC, static_cast<int>(videoCodec))) emit videoCodecChanged();
}

void StreamingPreferences::setPlayAudioOnHost(bool playAudioOnHost)
{
    if (store(SER_HOSTAUDIO, playAudioOnHost)) emit playAudioOnHostChanged();
}

void StreamingPreferences::setShowStats(bool showStats)
{
    if (store(SER_SHOWSTATS, showStats)) emit showStatsChanged();
}

void StreamingPreferences::setTouchPassthrough(bool touchPassthrough)
{
    if (store(SER_TOUCHPASSTHROUGH, touchPassthrough)) emit touchPassthroughChanged();
}

void StreamingPreferences::setTrackpadMode(bool trackpadMode)
{
    if (store(SER_TRACKPADMODE, trackpadMode)) emit trackpadModeChanged();
}

void StreamingPreferences::setPhoneRumble(bool phoneRumble)
{
    if (store(SER_PHONERUMBLE, phoneRumble)) emit phoneRumbleChanged();
}

void StreamingPreferences::setPhoneMotion(bool phoneMotion)
{
    if (store(SER_PHONEMOTION, phoneMotion)) emit phoneMotionChanged();
}

bool StreamingPreferences::store(const char *key, const QVariant &value)
{
    if (_settings.contains(key) && _settings.value(key) == value) {
        return false;
    }

    _settings.setValue(key, value);
    return true;
}
