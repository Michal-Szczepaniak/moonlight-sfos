#include "phonemotion.h"

#include <Limelight.h>

static const float RotationThreshold = 3.0f;

PhoneMotion::PhoneMotion(QObject *parent)
    : QObject(parent)
{
    connect(&_accelerometer, &QSensor::readingChanged, this, &PhoneMotion::onAccelerometerReading);
    connect(&_gyroscope, &QSensor::readingChanged, this, &PhoneMotion::onGyroscopeReading);
}

void PhoneMotion::setReportRate(int motionType, int reportRateHz)
{
    const bool enabled = reportRateHz > 0;

    if (motionType == LI_MOTION_TYPE_GYRO) {
        _gyroscopeRequested = enabled;
        if (enabled) {
            _gyroscope.setDataRate(reportRateHz);
            _gyroscope.start();
        } else {
            _gyroscope.stop();
        }
    } else if (motionType == LI_MOTION_TYPE_ACCEL) {
        _accelerometerRequested = enabled;
        if (enabled) {
            _accelerometer.setDataRate(reportRateHz);
        }
    }
    updateAccelerometer();
}

void PhoneMotion::stopAll()
{
    _accelerometerRequested = false;
    _gyroscopeRequested = false;
    _gyroscope.stop();
    _accelerometer.stop();
}

void PhoneMotion::updateAccelerometer()
{
    if (_accelerometerRequested || _gyroscopeRequested) {
        _accelerometer.start();
    } else {
        _accelerometer.stop();
    }
}

void PhoneMotion::updateRotation(float deviceX)
{
    if (deviceX > RotationThreshold) {
        _topLeft = true;
    } else if (deviceX < -RotationThreshold) {
        _topLeft = false;
    }
}

void PhoneMotion::toLandscape(float deviceX, float deviceY, float &x, float &y) const
{
    if (_topLeft) {
        x = -deviceY;
        y = deviceX;
    } else {
        x = deviceY;
        y = -deviceX;
    }
}

void PhoneMotion::onAccelerometerReading()
{
    const QAccelerometerReading *reading = _accelerometer.reading();
    if (!reading) {
        return;
    }

    const float deviceX = static_cast<float>(reading->x());
    const float deviceY = static_cast<float>(reading->y());
    updateRotation(deviceX);

    if (!_accelerometerRequested) {
        return;
    }

    float x = 0;
    float y = 0;
    toLandscape(deviceX, deviceY, x, y);
    emit motion(LI_MOTION_TYPE_ACCEL, x, y, static_cast<float>(reading->z()));
}

void PhoneMotion::onGyroscopeReading()
{
    const QGyroscopeReading *reading = _gyroscope.reading();
    if (!reading || !_gyroscopeRequested) {
        return;
    }

    float x = 0;
    float y = 0;
    toLandscape(static_cast<float>(reading->x()), static_cast<float>(reading->y()), x, y);
    emit motion(LI_MOTION_TYPE_GYRO, x, y, static_cast<float>(reading->z()));
}
