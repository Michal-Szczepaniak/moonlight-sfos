#include "player.h"

#include <QMatrix4x4>
#include <QPainter>

#include "renderernemo.h"

#include <gst/app/gstappsrc.h>
#include <initializer_list>

static const GstClockTime lowLatencyPlayoutDelay = 30 * GST_MSECOND;
static const GstClockTime deepBufferPlayoutDelay = 200 * GST_MSECOND;

static gboolean logBusMessage(GstBus *, GstMessage *message, gpointer)
{
    GError *error = nullptr;
    gchar *details = nullptr;

    switch (GST_MESSAGE_TYPE(message)) {
    case GST_MESSAGE_ERROR:
        gst_message_parse_error(message, &error, &details);
        qWarning() << "GStreamer error from" << GST_OBJECT_NAME(message->src) << error->message << details;
        break;
    case GST_MESSAGE_WARNING:
        gst_message_parse_warning(message, &error, &details);
        qWarning() << "GStreamer warning from" << GST_OBJECT_NAME(message->src) << error->message << details;
        break;
    default:
        break;
    }

    if (error) {
        g_error_free(error);
    }
    g_free(details);

    return TRUE;
}

static GstElement *createPipeline(const char *name)
{
    GstElement *pipeline = gst_pipeline_new(name);
    GstBus *bus = gst_element_get_bus(pipeline);
    gst_bus_add_watch(bus, logBusMessage, nullptr);
    gst_object_unref(bus);

    return pipeline;
}

static void releasePipeline(GstElement *&pipeline)
{
    if (!pipeline) {
        return;
    }

    gst_element_set_state(pipeline, GST_STATE_NULL);

    GstBus *bus = gst_element_get_bus(pipeline);
    gst_bus_remove_watch(bus);
    gst_object_unref(bus);

    gst_object_unref(pipeline);
    pipeline = nullptr;
}

static void releaseUnaddedElements(std::initializer_list<GstElement *> elements)
{
    for (GstElement *element : elements) {
        if (element) {
            gst_object_unref(element);
        }
    }
}

Player::Player(QQuickItem *parent)
    : QQuickPaintedItem(parent)
    , _renderer(new QtCamViewfinderRendererNemo(this))
{
    setRenderTarget(QQuickPaintedItem::FramebufferObject);
    setSmooth(false);
    setAntialiasing(false);
    _videoSink = _renderer->sinkElement();

    connect(_renderer, &QtCamViewfinderRendererNemo::updateRequested, this, &Player::onUpdateRequested);
    connect(_renderer, &QtCamViewfinderRendererNemo::renderAreaChanged, this, &Player::videoAreaChanged);
}

Player::~Player()
{
    releasePipeline(_pipeline);
    releasePipeline(_audioPipeline);
}

QRectF Player::getVideoArea() const
{
    return _renderer->renderArea();
}

bool Player::setupVideo(bool hevc)
{
    _pipeline = createPipeline("moonlight-video");
    _appsrc = gst_element_factory_make("appsrc", nullptr);
    GstElement *parser = gst_element_factory_make(hevc ? "h265parse" : "h264parse", nullptr);
    GstElement *decoder = gst_element_factory_make("droidvdec", nullptr);

    if (!_appsrc || !parser || !decoder || !_videoSink) {
        qWarning() << "Failed to create video pipeline elements";
        releaseUnaddedElements({_appsrc, parser, decoder});
        releasePipeline(_pipeline);
        _appsrc = nullptr;
        return false;
    }

    GstCaps *caps = gst_caps_new_simple(
        hevc ? "video/x-h265" : "video/x-h264",
        "stream-format",
        G_TYPE_STRING,
        "byte-stream",
        "alignment",
        G_TYPE_STRING,
        "au",
        nullptr
    );
    g_object_set(_appsrc, "caps", caps, "is-live", TRUE, "format", GST_FORMAT_TIME, "do-timestamp", TRUE, nullptr);
    g_object_set(_videoSink, "sync", FALSE, nullptr);
    gst_caps_unref(caps);

    GstCaps *decoderCaps = gst_caps_new_simple(
        hevc ? "video/x-h265" : "video/x-h264",
        "stream-format",
        G_TYPE_STRING,
        hevc ? "hvc1" : "avc",
        "alignment",
        G_TYPE_STRING,
        "au",
        nullptr
    );

    gst_bin_add_many(GST_BIN(_pipeline), _appsrc, parser, decoder, _videoSink, nullptr);
    const bool linked = gst_element_link(_appsrc, parser)
        && gst_element_link_filtered(parser, decoder, decoderCaps)
        && gst_element_link(decoder, _videoSink);
    gst_caps_unref(decoderCaps);

    if (!linked) {
        qWarning() << "Failed to link video pipeline";
        releasePipeline(_pipeline);
        _appsrc = nullptr;
        _videoSink = nullptr;
        return false;
    }

    return true;
}

void Player::startVideo()
{
    if (_pipeline) {
        gst_element_set_state(_pipeline, GST_STATE_PLAYING);
    }
}

void Player::pushFrame(const QByteArray &frame)
{
    GstBuffer *buffer = gst_buffer_new_allocate(nullptr, frame.size(), nullptr);
    gst_buffer_fill(buffer, 0, frame.constData(), frame.size());
    gst_app_src_push_buffer(GST_APP_SRC(_appsrc), buffer);
}

void Player::stopVideo()
{
    if (_pipeline) {
        gst_element_set_state(_pipeline, GST_STATE_NULL);
    }
}

bool Player::setupAudio(int sampleRate, int channelCount, int samplesPerFrame)
{
    _audioFrameDuration = gst_util_uint64_scale(samplesPerFrame, GST_SECOND, sampleRate);
    _playoutDelayChosen = false;

    _audioPipeline = createPipeline("moonlight-audio");
    _audioSource = gst_element_factory_make("appsrc", nullptr);
    GstElement *decoder = gst_element_factory_make("opusdec", nullptr);
    GstElement *sink = gst_element_factory_make("pulsesink", nullptr);

    if (!_audioSource || !decoder || !sink) {
        qWarning() << "Failed to create audio pipeline elements";
        releaseUnaddedElements({_audioSource, decoder, sink});
        releasePipeline(_audioPipeline);
        _audioSource = nullptr;
        return false;
    }

    GstCaps *caps = gst_caps_new_simple(
        "audio/x-opus",
        "rate",
        G_TYPE_INT,
        sampleRate,
        "channels",
        G_TYPE_INT,
        channelCount,
        "channel-mapping-family",
        G_TYPE_INT,
        0,
        nullptr
    );
    const guint64 maxQueuedAudio = 200 * GST_MSECOND;
    g_object_set(
        _audioSource,
        "caps",
        caps,
        "is-live",
        TRUE,
        "format",
        GST_FORMAT_TIME,
        "do-timestamp",
        TRUE,
        "max-time",
        maxQueuedAudio,
        "leaky-type",
        GST_APP_LEAKY_TYPE_DOWNSTREAM,
        nullptr
    );
    gst_caps_unref(caps);

    const gint64 pulseBufferMicroseconds = 200000;
    const gint64 pulseSegmentMicroseconds = 10000;
    g_object_set(
        sink,
        "sync",
        TRUE,
        "buffer-time",
        pulseBufferMicroseconds,
        "latency-time",
        pulseSegmentMicroseconds,
        nullptr
    );

    gst_pipeline_set_latency(GST_PIPELINE(_audioPipeline), deepBufferPlayoutDelay);
    _audioSink = sink;

    gst_bin_add_many(GST_BIN(_audioPipeline), _audioSource, decoder, sink, nullptr);
    if (!gst_element_link_many(_audioSource, decoder, sink, nullptr)) {
        qWarning() << "Failed to link audio pipeline";
        releasePipeline(_audioPipeline);
        _audioSource = nullptr;
        return false;
    }

    return true;
}

void Player::startAudio()
{
    if (_audioPipeline) {
        gst_element_set_state(_audioPipeline, GST_STATE_PLAYING);
    }
}

void Player::pushAudioSample(const char *data, int length)
{
    GstBuffer *buffer = gst_buffer_new_allocate(nullptr, length, nullptr);
    gst_buffer_fill(buffer, 0, data, length);
    GST_BUFFER_DURATION(buffer) = _audioFrameDuration;

    gst_app_src_push_buffer(GST_APP_SRC(_audioSource), buffer);

    if (!_playoutDelayChosen) {
        choosePlayoutDelay();
    }
}

int Player::queuedAudioMs() const
{
    if (!_audioSource) {
        return 0;
    }

    guint64 level = 0;
    g_object_get(_audioSource, "current-level-time", &level, nullptr);
    return int(level / GST_MSECOND);
}

void Player::choosePlayoutDelay()
{
    gchar *device = nullptr;
    g_object_get(_audioSink, "current-device", &device, nullptr);
    if (!device || !*device) {
        g_free(device);
        return;
    }

    const bool lowLatencySink = g_strrstr(device, "primary_output") || g_strrstr(device, "low_latency");
    const GstClockTime delay = lowLatencySink ? lowLatencyPlayoutDelay : deepBufferPlayoutDelay;
    gst_pipeline_set_latency(GST_PIPELINE(_audioPipeline), delay);

    g_free(device);
    _playoutDelayChosen = true;
}

void Player::stopAudio()
{
    if (_audioPipeline) {
        gst_element_set_state(_audioPipeline, GST_STATE_NULL);
    }
}

void Player::paint(QPainter *painter)
{
    painter->fillRect(contentsBoundingRect(), Qt::black);

    const bool nativePainting = _renderer->needsNativePainting();
    if (nativePainting) {
        painter->beginNativePainting();
    }

    _renderer->paint(QMatrix4x4(painter->combinedTransform()), painter->viewport());

    if (nativePainting) {
        painter->endNativePainting();
    }
}

void Player::geometryChanged(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickPaintedItem::geometryChanged(newGeometry, oldGeometry);
    _renderer->resize(newGeometry.size());
}

void Player::onUpdateRequested()
{
    update();
}
