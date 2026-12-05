#pragma once

#include <QObject>
#include <QTimer>
#include <QFeedbackHapticsEffect>
#include <SDL.h>

#include "phonemotion.h"
#include "session.h"

class Gamepads : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Session *session READ getSession WRITE setSession NOTIFY sessionChanged)
    Q_PROPERTY(bool phoneRumble READ getPhoneRumble WRITE setPhoneRumble NOTIFY phoneRumbleChanged)
    Q_PROPERTY(bool phoneMotion READ getPhoneMotion WRITE setPhoneMotion NOTIFY phoneMotionChanged)

public:
    explicit Gamepads(QObject *parent = nullptr);
    ~Gamepads() override;

    Session *getSession() const;
    void setSession(Session *session);
    bool getPhoneRumble() const;
    void setPhoneRumble(bool phoneRumble);
    bool getPhoneMotion() const;
    void setPhoneMotion(bool phoneMotion);

    Q_INVOKABLE QString testRumble();

signals:
    void sessionChanged();
    void phoneRumbleChanged();
    void phoneMotionChanged();
    void buttonPressed();

private:
    static constexpr int MaxControllers = 4;
    static constexpr int MotionSlot = 0;

    bool hasPhoneMotion(int slot) const;
    void setMotionEventState(int slot, int motionType, int reportRateHz);
    void sendMotion(int motionType, float x, float y, float z);
    void stopMotion();

    void pollEvents();
    void addController(int deviceIndex);
    void removeController(int instanceId);
    void announceControllers();
    void rumble(int slot, int lowFrequency, int highFrequency);
    void rumblePhone(int lowFrequency, int highFrequency);
    void sendState(int slot);
    int slotForInstance(int instanceId) const;
    int activeMask() const;

    Session *_session = nullptr;
    QTimer _pollTimer;
    QFeedbackHapticsEffect _phoneEffect;
    bool _phoneRumble = false;
    PhoneMotion _phoneMotion;
    bool _phoneMotionEnabled = false;
    SDL_GameController *_controllers[MaxControllers] = {};
};
