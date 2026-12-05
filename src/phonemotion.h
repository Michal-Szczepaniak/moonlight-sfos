#pragma once

#include <QAccelerometer>
#include <QGyroscope>
#include <QObject>

class PhoneMotion : public QObject
{
    Q_OBJECT

public:
    explicit PhoneMotion(QObject *parent = nullptr);

    void setReportRate(int motionType, int reportRateHz);
    void stopAll();

signals:
    void motion(int motionType, float x, float y, float z);

private:
    void onAccelerometerReading();
    void onGyroscopeReading();
    void updateAccelerometer();
    void updateRotation(float deviceX);
    void toLandscape(float deviceX, float deviceY, float &x, float &y) const;

    QAccelerometer _accelerometer;
    QGyroscope _gyroscope;
    bool _accelerometerRequested = false;
    bool _gyroscopeRequested = false;
    bool _topLeft = true;
};
