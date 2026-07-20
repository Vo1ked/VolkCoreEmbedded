#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/ButtonLocalData.h>

ButtonStateMachine::ButtonStateMachine(
    byte pin,
    byte pinModeValue,
    byte pressedPinLevel
    #if !defined(ESP32)
    ,byte interruptSlot
    #endif
)
    : _pin(pin),
      _pinModeValue(pinModeValue),
      _pressedPinLevel(pressedPinLevel),
        #if !defined(ESP32)
        ,_interruptSlot(interruptSlot)
        #endif
{
    _data = ButtonLocalData();
}

ButtonStateMachine::~ButtonStateMachine()
{
    End();
}

#if !defined(ESP32)
ButtonStateMachine*
ButtonStateMachine::_interruptInstances[InterruptSlotCount] =
{
    nullptr,
    nullptr,
    nullptr,
    nullptr
};

void ButtonStateMachine::DispatchInterrupt(byte interruptSlot)
{
    ButtonStateMachine* buttonStateMachine =
        _interruptInstances[interruptSlot];

    if (buttonStateMachine != nullptr)
    {
        buttonStateMachine->CaptureVoltageChangeFromInterrupt();
    }
}

void ButtonStateMachine::OnInterruptSlot0()
{
    DispatchInterrupt(0);
}

void ButtonStateMachine::OnInterruptSlot1()
{
    DispatchInterrupt(1);
}

void ButtonStateMachine::OnInterruptSlot2()
{
    DispatchInterrupt(2);
}

void ButtonStateMachine::OnInterruptSlot3()
{
    DispatchInterrupt(3);
}
#endif

void ButtonStateMachine::Begin(std::unique_ptr<ButtonState> startState, ButtonSubscription onStateChanged)
{
    if (_isStarted)
    {
        return;
    }

    pinMode(_pin, _pinModeValue);
    _onStateChanged = onStateChanged;
    _isPressed = IsPressedPinLevel(digitalRead(_pin));
    _hasPendingInterrupt = false;
    _isStarted = true;

#if defined(ESP32)
    attachInterruptArg(
        digitalPinToInterrupt(_pin),
        OnPinVoltageChangedInterrupt,
        this,
        CHANGE);
#else
    attachInterrupt(
        digitalPinToInterrupt(_pin),
        OnPinVoltageChangedInterrupt,
        CHANGE);
#endif
    SetState(std::move(startState));
    ApplyPendingState();
}

void ButtonStateMachine::End()
{
    if (!_isStarted)
    {
        return;
    }

    
    #if !defined(ESP32)
    detachInterrupt(_interruptSlot);
    
    if (_interruptInstances[_interruptSlot] == this)
    {
        _interruptInstances[_interruptSlot] = nullptr;
    }
    #endif
    
    detachInterrupt(digitalPinToInterrupt(_pin));
    _currentState = nullptr;
    _hasPendingInterrupt = false;
    _isStarted = false;
    _pendingState = nullptr;
    _onStateChanged = ButtonSubscription{};
}

void ButtonStateMachine::Tick()
{
    if (!_isStarted)
    {
        return;
    }

    ProcessPendingInterrupt();

    if (_currentState != nullptr)
    {
        _currentState->Tick(millis());
    }
    ApplyPendingState();
}

void ButtonStateMachine::SetState(std::unique_ptr<ButtonState> nextState ){
    _pendingState = std::move(nextState);
}

void ButtonStateMachine::ApplyPendingState()
{
    if (_pendingState == nullptr)
    {
        return;
    }

    if (_currentState != nullptr)
    {
        _currentState.get()->Exit();

        if (!_currentState.get()->CanBeDisposed())
        {
            return;
        }
    }

    _currentState = std::move(_pendingState);
    _currentState.get()->SetLocalData(_data);
    _currentState->Enter();

    if (_onStateChanged.callback != nullptr)
    {
        _onStateChanged.callback(_onStateChanged.context,*this);
    }
    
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
    if (_interruptSlot >= InterruptSlotCount)
    {
        return;
    }

    _interruptInstances[_interruptSlot] = this;

    switch (_interruptSlot)
    {
        case 0:
            attachInterrupt(0, OnInterruptSlot0, CHANGE);
            break;

        case 1:
            attachInterrupt(1, OnInterruptSlot1, CHANGE);
            break;

        case 2:
            attachInterrupt(2, OnInterruptSlot2, CHANGE);
            break;

        case 3:
            attachInterrupt(3, OnInterruptSlot3, CHANGE);
            break;
    }
}
#endif

void IRAM_ATTR ButtonStateMachine::CaptureVoltageChangeFromInterrupt()
{
    const int pinLevel = digitalRead(_pin);

    if (pinLevel == _pressedPinLevel)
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
}

bool ButtonStateMachine::IsPressedPinLevel(int pinLevel) const
{
    return pinLevel == _pressedPinLevel;
}
