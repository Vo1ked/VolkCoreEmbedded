#include <Input/ButtonStateMachine/ButtonStateMachine.h>

#include <Events/Events.h>
#include <Input/ButtonStateMachine/HoldState.h>
#include <Input/ButtonStateMachine/NoPressState.h>
#include <Input/ButtonStateMachine/ReleaseState.h>
#include <Input/ButtonStateMachine/StartPressState.h>

ButtonStateMachine::ButtonStateMachine(
    byte pin,
    byte pinModeValue,
    byte pressedPinLevel
    #if !defined(ESP32)
    , byte interruptSlot
    #endif
)
    : _pin(pin),
      _pinModeValue(pinModeValue),
      _pressedPinLevel(pressedPinLevel)
      #if !defined(ESP32)
      , _interruptSlot(interruptSlot)
      #endif
{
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
        buttonStateMachine->CapturePinChangeFromInterrupt();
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

bool ButtonStateMachine::Begin()
{
    return BeginDefault(
        DefaultButtonStateConfiguration{},
        nullptr,
        nullptr
    );
}

bool ButtonStateMachine::Begin(
    const ButtonSubscription& onStateChanged
)
{
    return BeginDefault(
        DefaultButtonStateConfiguration{},
        onStateChanged.context,
        onStateChanged.callback
    );
}

bool ButtonStateMachine::Begin(
    const DefaultButtonStateConfiguration& configuration
)
{
    return BeginDefault(configuration, nullptr, nullptr);
}

bool ButtonStateMachine::Begin(
    const DefaultButtonStateConfiguration& configuration,
    const ButtonSubscription& onStateChanged
)
{
    return BeginDefault(
        configuration,
        onStateChanged.context,
        onStateChanged.callback
    );
}

bool ButtonStateMachine::Begin(
    ButtonStateGraph&& stateGraph,
    ButtonStateId startStateId
)
{
    return BeginGraph(
        std::move(stateGraph),
        startStateId,
        nullptr,
        nullptr
    );
}

bool ButtonStateMachine::Begin(
    ButtonStateGraph&& stateGraph,
    ButtonStateId startStateId,
    const ButtonSubscription& onStateChanged
)
{
    return BeginGraph(
        std::move(stateGraph),
        startStateId,
        onStateChanged.context,
        onStateChanged.callback
    );
}

bool ButtonStateMachine::BeginDefault(
    const DefaultButtonStateConfiguration& configuration,
    void* callbackContext,
    StateChangedCallback callback
)
{
    ButtonStateGraph stateGraph(*this);

    const ButtonStateId noPressStateId =
        stateGraph.AddState<NoPressState>();
    const ButtonStateId startPressStateId =
        stateGraph.AddState<StartPressState>();
    const ButtonStateId holdStateId =
        stateGraph.AddState<HoldState>(
            configuration.debounceMilliseconds
        );
    const ButtonStateId releaseStateId =
        stateGraph.AddState<ReleaseState>();

    const bool wereTransitionsAdded =
        stateGraph.AddTransition(
            noPressStateId,
            ButtonStateEventIds::Pressed,
            startPressStateId
        ) &&
        stateGraph.AddTransition(
            startPressStateId,
            ButtonStateEventIds::Completed,
            holdStateId
        ) &&
        stateGraph.AddTransition(
            holdStateId,
            ButtonStateEventIds::Released,
            releaseStateId
        ) &&
        stateGraph.AddTransition(
            releaseStateId,
            ButtonStateEventIds::Completed,
            noPressStateId
        );

    if (!wereTransitionsAdded)
    {
        return false;
    }

    return BeginGraph(
        std::move(stateGraph),
        noPressStateId,
        callbackContext,
        callback
    );
}

bool ButtonStateMachine::BeginGraph(
    ButtonStateGraph&& stateGraph,
    ButtonStateId startStateId,
    void* callbackContext,
    StateChangedCallback callback
)
{
    if (
        _isStarted ||
        !stateGraph.BelongsTo(*this) ||
        !stateGraph.ContainsState(startStateId)
    )
    {
        return false;
    }

    pinMode(_pin, _pinModeValue);

    _stateGraph = std::make_unique<ButtonStateGraph>(
        std::move(stateGraph)
    );
    _stateChangedContext = callbackContext;
    _stateChangedCallback = callback;
    _isPressed = IsPressedPinLevel(digitalRead(_pin));
    _hasPendingInterrupt = false;
    _hasPendingState = false;
    _currentState = nullptr;
    _currentStateId = InvalidButtonStateId;
    _pendingStateId = InvalidButtonStateId;

    if (!RegisterInterrupt())
    {
        _stateGraph.reset();
        _stateChangedContext = nullptr;
        _stateChangedCallback = nullptr;
        return false;
    }

    _isStarted = true;
    SetState(startStateId);
    ApplyPendingState();
    return true;
}

void ButtonStateMachine::End()
{
    if (!_isStarted)
    {
        return;
    }

    UnregisterInterrupt();

    _isStarted = false;
    _hasPendingInterrupt = false;
    _hasPendingState = false;
    _currentState = nullptr;
    _currentStateId = InvalidButtonStateId;
    _pendingStateId = InvalidButtonStateId;
    _stateChangedContext = nullptr;
    _stateChangedCallback = nullptr;
    _stateGraph.reset();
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

bool ButtonStateMachine::SetState(ButtonStateId stateId)
{
    if (
        _stateGraph == nullptr ||
        !_stateGraph->ContainsState(stateId)
    )
    {
        return false;
    }

    _pendingStateId = stateId;
    _hasPendingState = true;
    return true;
}

bool ButtonStateMachine::RequestTransition(
    ButtonStateEventId eventId
)
{
    if (
        _stateGraph == nullptr ||
        _currentStateId == InvalidButtonStateId
    )
    {
        return false;
    }

    ButtonStateId targetStateId = InvalidButtonStateId;

    if (
        !_stateGraph->TryGetTargetStateId(
            _currentStateId,
            eventId,
            targetStateId
        )
    )
    {
        return false;
    }

    return SetState(targetStateId);
}

bool ButtonStateMachine::IsPressed() const
{
    return _isPressed;
}

ButtonStateId ButtonStateMachine::GetCurrentStateId() const
{
    return _currentStateId;
}

ButtonState* ButtonStateMachine::GetCurrentState()
{
    return _currentState;
}

const ButtonState* ButtonStateMachine::GetCurrentState() const
{
    return _currentState;
}

bool ButtonStateMachine::RegisterInterrupt()
{
    #if defined(ESP32)
    attachInterruptArg(
        digitalPinToInterrupt(_pin),
        OnPinVoltageChangedInterrupt,
        this,
        CHANGE
    );
    #else
    if (
        _interruptSlot >= InterruptSlotCount ||
        (
            _interruptInstances[_interruptSlot] != nullptr &&
            _interruptInstances[_interruptSlot] != this
        )
    )
    {
        return false;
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
    #endif

    return true;
}

void ButtonStateMachine::UnregisterInterrupt()
{
    #if defined(ESP32)
    detachInterrupt(digitalPinToInterrupt(_pin));
    #else
    detachInterrupt(_interruptSlot);

    if (_interruptInstances[_interruptSlot] == this)
    {
        _interruptInstances[_interruptSlot] = nullptr;
    }
    #endif
}

#if defined(ESP32)
void IRAM_ATTR ButtonStateMachine::OnPinVoltageChangedInterrupt(
    void* context
)
{
    ButtonStateMachine* buttonStateMachine =
        static_cast<ButtonStateMachine*>(context);

    if (buttonStateMachine != nullptr)
    {
        buttonStateMachine->CapturePinChangeFromInterrupt();
    }
}
#endif

void IRAM_ATTR ButtonStateMachine::CapturePinChangeFromInterrupt()
{
    _interruptedPinLevel = digitalRead(_pin);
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
    const unsigned long interruptMicroseconds =
        _lastInterruptMicroseconds;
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

    _isPressed = IsPressedPinLevel(stablePinLevel);
}

bool ButtonStateMachine::IsPressedPinLevel(int pinLevel) const
{
    return pinLevel == _pressedPinLevel;
}

void ButtonStateMachine::ApplyPendingState()
{
    if (!_hasPendingState || _stateGraph == nullptr)
    {
        return;
    }

    ButtonState* nextState =
        _stateGraph->FindState(_pendingStateId);

    if (nextState == nullptr)
    {
        _hasPendingState = false;
        _pendingStateId = InvalidButtonStateId;
        return;
    }

    if (_currentState != nullptr)
    {
        _currentState->Exit();

        if (!_currentState->CanBeDisposed())
        {
            return;
        }
    }

    const ButtonStateId nextStateId = _pendingStateId;
    _hasPendingState = false;
    _pendingStateId = InvalidButtonStateId;
    _currentState = nextState;
    _currentStateId = nextStateId;

    _currentState->PrepareForEnter();
    _currentState->Enter();

    if (_stateChangedCallback != nullptr)
    {
        _stateChangedCallback(_stateChangedContext, *this);
    }
}

ButtonLocalData& ButtonStateMachine::GetLocalData()
{
    return _data;
}
