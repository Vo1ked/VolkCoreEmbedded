#include <Input/ButtonStateMachine.h>

#if !defined(ESP32)
ButtonStateMachine* ButtonStateMachine::_interruptInstance = nullptr;
#endif

ButtonStateMachine::ButtonStateMachine(
    byte pin,
    Callback onStartPress,
    Callback onHold,
    Callback onRelease,
    byte pinModeValue,
    byte pressedPinLevel,
    unsigned long debounceMilliseconds,
    unsigned long holdMilliseconds)
    : _pin(pin),
      _pinModeValue(pinModeValue),
      _pressedPinLevel(pressedPinLevel),
      _debounceMicroseconds(debounceMilliseconds * 1000UL),
      _holdMilliseconds(holdMilliseconds),
      _onStartPress(onStartPress),
      _onHold(onHold),
      _onRelease(onRelease),
      _startPressState(*this),
      _holdState(*this),
      _releaseState(*this)
{
}

ButtonStateMachine::~ButtonStateMachine()
{
    End();
}

void ButtonStateMachine::Begin()
{
    if (_isBegun)
    {
        return;
    }

    pinMode(_pin, _pinModeValue);

    _isPressed = IsPressedPinLevel(digitalRead(_pin));
    _hasPendingInterrupt = false;
    _currentState = &_releaseState;
    _isBegun = true;

#if defined(ESP32)
    attachInterruptArg(
        digitalPinToInterrupt(_pin),
        OnPinVoltageChangedInterrupt,
        this,
        CHANGE);
#else
    _interruptInstance = this;
    attachInterrupt(
        digitalPinToInterrupt(_pin),
        OnPinVoltageChangedInterrupt,
        CHANGE);
#endif

    if (_isPressed)
    {
        TransitionToStartPressState();
    }
}

void ButtonStateMachine::End()
{
    if (!_isBegun)
    {
        return;
    }

    detachInterrupt(digitalPinToInterrupt(_pin));

#if !defined(ESP32)
    if (_interruptInstance == this)
    {
        _interruptInstance = nullptr;
    }
#endif

    _currentState = nullptr;
    _hasPendingInterrupt = false;
    _isBegun = false;
}

void ButtonStateMachine::Tick()
{
    if (!_isBegun)
    {
        return;
    }

    ProcessPendingInterrupt();

    if (_currentState != nullptr)
    {
        _currentState->Tick(millis());
    }
}

bool ButtonStateMachine::IsPressed() const
{
    return _isPressed;
}

#if defined(ESP32)
void IRAM_ATTR ButtonStateMachine::OnPinVoltageChangedInterrupt(void* context)
{
    ButtonStateMachine* buttonStateMachine = static_cast<ButtonStateMachine*>(context);

    if (buttonStateMachine != nullptr)
    {
        buttonStateMachine->CaptureVoltageChangeFromInterrupt();
    }
}
#else
void IRAM_ATTR ButtonStateMachine::OnPinVoltageChangedInterrupt()
{
    if (_interruptInstance != nullptr)
    {
        _interruptInstance->CaptureVoltageChangeFromInterrupt();
    }
}
#endif

void IRAM_ATTR ButtonStateMachine::CaptureVoltageChangeFromInterrupt()
{
    const int pinLevel = digitalRead(_pin);

    if (pinLevel == HIGH)
    {
        CaptureRisingVoltageInterrupt();
    }
    else
    {
        CaptureFallingVoltageInterrupt();
    }
}

void IRAM_ATTR ButtonStateMachine::CaptureRisingVoltageInterrupt()
{
    _interruptedPinLevel = HIGH;
    _lastInterruptMicroseconds = micros();
    _hasPendingInterrupt = true;
}

void IRAM_ATTR ButtonStateMachine::CaptureFallingVoltageInterrupt()
{
    _interruptedPinLevel = LOW;
    _lastInterruptMicroseconds = micros();
    _hasPendingInterrupt = true;
}

void ButtonStateMachine::ProcessPendingInterrupt()
{
    if (!_hasPendingInterrupt)
    {
        return;
    }

    noInterrupts();
    const unsigned long interruptMicroseconds = _lastInterruptMicroseconds;
    const int interruptedPinLevel = _interruptedPinLevel;
    interrupts();

    const unsigned long elapsedMicroseconds = micros() - interruptMicroseconds;

    if (elapsedMicroseconds < _debounceMicroseconds)
    {
        return;
    }

    const int stablePinLevel = digitalRead(_pin);

    if (stablePinLevel != interruptedPinLevel)
    {
        return;
    }

    noInterrupts();

    if (_lastInterruptMicroseconds == interruptMicroseconds)
    {
        _hasPendingInterrupt = false;
    }

    interrupts();

    const bool isPressed = IsPressedPinLevel(stablePinLevel);

    if (isPressed == _isPressed)
    {
        return;
    }

    _isPressed = isPressed;

    if (_currentState == nullptr)
    {
        return;
    }

    if (_isPressed)
    {
        _currentState->OnPressed();
    }
    else
    {
        _currentState->OnReleased();
    }
}

bool ButtonStateMachine::IsPressedPinLevel(int pinLevel) const
{
    return pinLevel == _pressedPinLevel;
}

void ButtonStateMachine::TransitionTo(ButtonState& nextState)
{
    if (_currentState == &nextState)
    {
        return;
    }

    if (_currentState != nullptr)
    {
        _currentState->Exit();
    }

    _currentState = &nextState;
    _currentState->Enter();
}

void ButtonStateMachine::TransitionToStartPressState()
{
    TransitionTo(_startPressState);
}

void ButtonStateMachine::TransitionToHoldState()
{
    TransitionTo(_holdState);
}

void ButtonStateMachine::TransitionToReleaseState()
{
    TransitionTo(_releaseState);
}

void ButtonStateMachine::InvokeStartPressCallback()
{
    if (_onStartPress != nullptr)
    {
        _onStartPress();
    }
}

void ButtonStateMachine::InvokeHoldCallback()
{
    if (_onHold != nullptr)
    {
        _onHold();
    }
}

void ButtonStateMachine::InvokeReleaseCallback()
{
    if (_onRelease != nullptr)
    {
        _onRelease();
    }
}

unsigned long ButtonStateMachine::GetHoldMilliseconds() const
{
    return _holdMilliseconds;
}
