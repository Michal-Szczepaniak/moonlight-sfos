#include "gamepads.h"

#include <QDebug>
#include <QStringList>

Gamepads::Gamepads(QObject *parent)
    : QObject(parent)
{
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_Init(SDL_INIT_GAMECONTROLLER) != 0) {
        qWarning() << "SDL_Init failed:" << SDL_GetError();
        return;
    }

    qDebug() << "SDL joysticks found:" << SDL_NumJoysticks();

    _pollTimer.setInterval(8);
    connect(&_pollTimer, &QTimer::timeout, this, &Gamepads::pollEvents);
    _pollTimer.start();

    connect(&_phoneMotion, &PhoneMotion::motion, this, &Gamepads::sendMotion);
}

Gamepads::~Gamepads()
{
    for (SDL_GameController *controller : _controllers) {
        if (controller) {
            SDL_GameControllerClose(controller);
        }
    }

    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
}

static int moonlightControllerType(SDL_GameController *controller)
{
    switch (SDL_GameControllerGetType(controller)) {
    case SDL_CONTROLLER_TYPE_XBOX360:
    case SDL_CONTROLLER_TYPE_XBOXONE:
        return LI_CTYPE_XBOX;
    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4:
    case SDL_CONTROLLER_TYPE_PS5:
        return LI_CTYPE_PS;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
        return LI_CTYPE_NINTENDO;
    default:
        return LI_CTYPE_UNKNOWN;
    }
}

void Gamepads::addController(int deviceIndex)
{
    for (int slot = 0; slot < MaxControllers; slot++) {
        if (_controllers[slot]) {
            continue;
        }

        SDL_GameController *controller = SDL_GameControllerOpen(deviceIndex);
        if (!controller) {
            qWarning() << "Failed to open gamepad:" << SDL_GetError();
            return;
        }

        _controllers[slot] = controller;
        SDL_GameControllerSetPlayerIndex(controller, slot);
        qDebug() << "Gamepad" << SDL_GameControllerName(controller) << "in slot" << slot;
        if (_session) {
            const int type = moonlightControllerType(controller);
            _session->sendControllerArrival(slot, activeMask(), type, hasPhoneMotion(slot));
        }
        return;
    }

    qWarning() << "No free gamepad slot";
}

void Gamepads::removeController(int instanceId)
{
    const int slot = slotForInstance(instanceId);
    if (slot < 0) {
        return;
    }

    SDL_GameControllerClose(_controllers[slot]);
    _controllers[slot] = nullptr;
    qDebug() << "Gamepad removed from slot" << slot;
    if (slot == MotionSlot) {
        stopMotion();
    }

    if (_session) {
        _session->sendControllerState(slot, activeMask(), 0, 0, 0, 0, 0, 0, 0);
    }
}

void Gamepads::announceControllers()
{
    for (int slot = 0; slot < MaxControllers; slot++) {
        if (_controllers[slot] && _session) {
            const int type = moonlightControllerType(_controllers[slot]);
            _session->sendControllerArrival(slot, activeMask(), type, hasPhoneMotion(slot));
        }
    }
}

void Gamepads::rumble(int slot, int lowFrequency, int highFrequency)
{
    const Uint32 rumbleDurationMs = 30000;

    if (_phoneRumble) {
        rumblePhone(lowFrequency, highFrequency);
    }

    if (slot < 0 || slot >= MaxControllers || !_controllers[slot]) {
        return;
    }

    SDL_GameControllerRumble(_controllers[slot], lowFrequency, highFrequency, rumbleDurationMs);
}

void Gamepads::rumblePhone(int lowFrequency, int highFrequency)
{
    const int rumbleDurationMs = 30000;

    const int strength = qMax(lowFrequency, highFrequency);
    if (strength == 0) {
        _phoneEffect.stop();
        return;
    }

    _phoneEffect.setIntensity(strength / 65535.0);
    _phoneEffect.setDuration(rumbleDurationMs);
    if (_phoneEffect.state() != QFeedbackEffect::Running) {
        _phoneEffect.start();
    }
}

QString Gamepads::testRumble()
{
    const Uint32 testDurationMs = 1000;

    QStringList results;
    if (_phoneRumble) {
        _phoneEffect.setIntensity(1.0);
        _phoneEffect.setDuration(testDurationMs);
        _phoneEffect.start();
        results << tr("Phone: rumble sent");
    }

    for (int slot = 0; slot < MaxControllers; slot++) {
        SDL_GameController *controller = _controllers[slot];
        if (!controller) {
            continue;
        }

        const QString name = QString::fromUtf8(SDL_GameControllerName(controller));
        if (SDL_GameControllerRumble(controller, 0xFFFF, 0xFFFF, testDurationMs) == 0) {
            results << tr("%1: rumble sent").arg(name);
        } else {
            const QString error = QString::fromUtf8(SDL_GetError());
            qWarning() << "Rumble failed for" << name << ":" << error;
            results << tr("%1: %2").arg(name, error);
        }
    }

    if (results.isEmpty()) {
        return tr("No gamepads connected");
    }
    return results.join(QLatin1Char('\n'));
}

static short invertAxis(short value)
{
    return value == -32768 ? 32767 : -value;
}

static unsigned char triggerValue(short value)
{
    return static_cast<unsigned char>(qMax<short>(value, 0) * 255 / 32767);
}

void Gamepads::sendState(int slot)
{
    static const struct {
        SDL_GameControllerButton button;
        int flag;
    } buttonFlags[] = {
        { SDL_CONTROLLER_BUTTON_A, A_FLAG },
        { SDL_CONTROLLER_BUTTON_B, B_FLAG },
        { SDL_CONTROLLER_BUTTON_X, X_FLAG },
        { SDL_CONTROLLER_BUTTON_Y, Y_FLAG },
        { SDL_CONTROLLER_BUTTON_DPAD_UP, UP_FLAG },
        { SDL_CONTROLLER_BUTTON_DPAD_DOWN, DOWN_FLAG },
        { SDL_CONTROLLER_BUTTON_DPAD_LEFT, LEFT_FLAG },
        { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, RIGHT_FLAG },
        { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, LB_FLAG },
        { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, RB_FLAG },
        { SDL_CONTROLLER_BUTTON_START, PLAY_FLAG },
        { SDL_CONTROLLER_BUTTON_BACK, BACK_FLAG },
        { SDL_CONTROLLER_BUTTON_LEFTSTICK, LS_CLK_FLAG },
        { SDL_CONTROLLER_BUTTON_RIGHTSTICK, RS_CLK_FLAG },
        { SDL_CONTROLLER_BUTTON_GUIDE, SPECIAL_FLAG },
    };

    if (slot < 0 || !_session) {
        return;
    }

    SDL_GameController *controller = _controllers[slot];
    int buttons = 0;
    for (const auto &mapping : buttonFlags) {
        if (SDL_GameControllerGetButton(controller, mapping.button)) {
            buttons |= mapping.flag;
        }
    }

    _session->sendControllerState(
        slot,
        activeMask(),
        buttons,
        triggerValue(SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT)),
        triggerValue(SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT)),
        SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX),
        invertAxis(SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY)),
        SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTX),
        invertAxis(SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_RIGHTY))
    );
}

int Gamepads::slotForInstance(int instanceId) const
{
    for (int slot = 0; slot < MaxControllers; slot++) {
        SDL_GameController *controller = _controllers[slot];
        if (controller && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller)) == instanceId) {
            return slot;
        }
    }
    return -1;
}

int Gamepads::activeMask() const
{
    int mask = 0;
    for (int slot = 0; slot < MaxControllers; slot++) {
        if (_controllers[slot]) {
            mask |= 1 << slot;
        }
    }
    return mask;
}

void Gamepads::pollEvents()
{
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_CONTROLLERDEVICEADDED:
            addController(event.cdevice.which);
            break;
        case SDL_CONTROLLERDEVICEREMOVED:
            removeController(event.cdevice.which);
            break;
        case SDL_CONTROLLERBUTTONDOWN:
            emit buttonPressed();
            sendState(slotForInstance(event.cbutton.which));
            break;
        case SDL_CONTROLLERBUTTONUP:
            sendState(slotForInstance(event.cbutton.which));
            break;
        case SDL_CONTROLLERAXISMOTION:
            sendState(slotForInstance(event.caxis.which));
            break;
        default:
            break;
        }
    }
}

Session *Gamepads::getSession() const
{
    return _session;
}

void Gamepads::setSession(Session *session)
{
    if (_session == session) {
        return;
    }

    if (_session) {
        disconnect(_session, &Session::streamStarted, this, &Gamepads::announceControllers);
        disconnect(_session, &Session::streamStopped, this, &Gamepads::stopMotion);
        disconnect(_session, &Session::rumble, this, &Gamepads::rumble);
        disconnect(_session, &Session::motionEventStateChanged, this, &Gamepads::setMotionEventState);
    }

    _phoneEffect.stop();
    stopMotion();
    _session = session;
    if (_session) {
        connect(_session, &Session::streamStarted, this, &Gamepads::announceControllers);
        connect(_session, &Session::streamStopped, this, &Gamepads::stopMotion);
        connect(_session, &Session::rumble, this, &Gamepads::rumble);
        connect(_session, &Session::motionEventStateChanged, this, &Gamepads::setMotionEventState);
    }
    emit sessionChanged();
}

bool Gamepads::getPhoneMotion() const
{
    return _phoneMotionEnabled;
}

void Gamepads::setPhoneMotion(bool phoneMotion)
{
    if (_phoneMotionEnabled == phoneMotion) {
        return;
    }

    _phoneMotionEnabled = phoneMotion;
    if (!_phoneMotionEnabled) {
        stopMotion();
    }
    emit phoneMotionChanged();
}

bool Gamepads::hasPhoneMotion(int slot) const
{
    return _phoneMotionEnabled && slot == MotionSlot;
}

void Gamepads::setMotionEventState(int slot, int motionType, int reportRateHz)
{
    qDebug() << "Host motion request: slot" << slot << "type" << motionType << "rate" << reportRateHz;
    if (hasPhoneMotion(slot) && _controllers[slot]) {
        _phoneMotion.setReportRate(motionType, reportRateHz);
    }
}

void Gamepads::sendMotion(int motionType, float x, float y, float z)
{
    if (_session && _controllers[MotionSlot]) {
        _session->sendControllerMotion(MotionSlot, motionType, x, y, z);
    }
}

void Gamepads::stopMotion()
{
    _phoneMotion.stopAll();
}

bool Gamepads::getPhoneRumble() const
{
    return _phoneRumble;
}

void Gamepads::setPhoneRumble(bool phoneRumble)
{
    if (_phoneRumble == phoneRumble) {
        return;
    }

    _phoneRumble = phoneRumble;
    if (!_phoneRumble) {
        _phoneEffect.stop();
    }
    emit phoneRumbleChanged();
}
