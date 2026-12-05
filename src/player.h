#pragma once

#include <QQuickPaintedItem>
#include <gst/gst.h>

class QtCamViewfinderRendererNemo;

class Player : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QRectF videoArea READ getVideoArea NOTIFY videoAreaChanged)

public:
    explicit Player(QQuickItem *parent = nullptr);
    ~Player() override;

    void paint(QPainter *painter) override;

    QRectF getVideoArea() const;

    bool setupVideo(bool hevc);
    void startVideo();
    void pushFrame(const QByteArray &frame);
    void stopVideo();
    bool setupAudio(int sampleRate, int channelCount, int samplesPerFrame);
    void startAudio();
    void pushAudioSample(const char *data, int length);
    int queuedAudioMs() const;
    void stopAudio();

protected:
    void geometryChanged(const QRectF &newGeometry, const QRectF &oldGeometry) override;

signals:
    void videoAreaChanged();

private slots:
    void onUpdateRequested();

private:
    void choosePlayoutDelay();

    QtCamViewfinderRendererNemo *_renderer;
    GstElement *_videoSink = nullptr;
    GstElement *_pipeline = nullptr;
    GstElement *_appsrc = nullptr;
    GstElement *_audioPipeline = nullptr;
    GstElement *_audioSource = nullptr;
    GstElement *_audioSink = nullptr;
    GstClockTime _audioFrameDuration = 0;
    bool _playoutDelayChosen = false;
};
