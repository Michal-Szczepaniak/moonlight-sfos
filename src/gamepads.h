#pragma once

#include <QObject>
#include <QTimer>
#include <QFeedbackHapticsEffect>
#include <SDL.h>

#include "session.h"

class Gamepads : public QObject
{
    Q_OBJECT
    Q_PROPERTY(Session *session READ getSession WRITE setSession NOTIFY sessionChanged)
    Q_PROPERTY(bool phoneRumble READ getPhoneRumble WRITE setPhoneRumble NOTIFY phoneRumbleChanged)

public:
    explicit Gamepads(QObject *parent = nullptr);
    ~Gamepads() override;

    Session *getSession() const;
    void setSession(Session *session);
    bool getPhoneRumble() const;
    void setPhoneRumble(bool phoneRumble);

    Q_INVOKABLE QString testRumble();

signals:
    void sessionChanged();
    void phoneRumbleChanged();
    void buttonPressed();

private:
    static constexpr int MaxControllers = 4;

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
    SDL_GameController *_controllers[MaxControllers] = {};
};
