#include "Input/Button.hpp"

Button::Button(
    const VolkCorePlatformApi& platformApi,
    const VolkCoreButtonConfiguration& configuration,
    VolkCoreButtonSubscription subscription
)
    : _platform(platformApi),
      _configuration(configuration),
      _subscription(subscription)
{
}

Button::~Button()
{
    Stop();
}

VolkCoreStatus Button::Start()
{
    if (_isStarted)
    {
        return VOLK_CORE_STATUS_ALREADY_INITIALIZED;
    }

    if (
        _configuration.pressed_level != 0 &&
        _configuration.pressed_level != 1
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    const VolkCoreStatus configureStatus =
        _platform.ConfigureDigitalInput(
            _configuration.pin,
            _configuration.pull
        );
    if (configureStatus != VOLK_CORE_STATUS_OK)
    {
        return configureStatus;
    }

    int32_t initialPinLevel = 0;
    const VolkCoreStatus readStatus =
        _platform.ReadDigitalInput(
            _configuration.pin,
            initialPinLevel
        );
    if (readStatus != VOLK_CORE_STATUS_OK)
    {
        return readStatus;
    }

    const uint64_t currentMilliseconds =
        _platform.GetMilliseconds();
    _stablePinLevel = initialPinLevel;
    _candidatePinLevel = initialPinLevel;
    _candidateSinceMilliseconds = currentMilliseconds;
    _isPressed =
        initialPinLevel == _configuration.pressed_level;
    _pressStartedMilliseconds = currentMilliseconds;
    _longPressWasReported = false;
    _hasPendingPinChange = false;

    const VolkCoreStatus interruptStatus =
        _platform.RegisterDigitalInputInterrupt(
            _configuration.pin,
            VOLK_CORE_DIGITAL_INTERRUPT_CHANGE,
            OnPinChanged,
            this
        );
    _isInterruptRegistered =
        interruptStatus == VOLK_CORE_STATUS_OK;

    _isStarted = true;

    if (_startStateId != VOLK_CORE_INVALID_BUTTON_STATE_ID)
    {
        SetState(_startStateId);
        ApplyPendingState();
    }

    return VOLK_CORE_STATUS_OK;
}

void Button::Stop()
{
    if (!_isStarted)
    {
        return;
    }

    if (_isInterruptRegistered)
    {
        _platform.UnregisterDigitalInputInterrupt(
            _configuration.pin
        );
    }

    const VolkCoreButtonStateDefinition* const currentState =
        FindState(_currentStateId);
    if (currentState != nullptr && currentState->on_exit != nullptr)
    {
        currentState->on_exit(
            currentState->context,
            _publicHandle
        );
    }

    _isStarted = false;
    _isInterruptRegistered = false;
    _hasPendingPinChange = false;
    _hasPendingState = false;
    _currentStateId = VOLK_CORE_INVALID_BUTTON_STATE_ID;
    _pendingStateId = VOLK_CORE_INVALID_BUTTON_STATE_ID;
    _currentEventId = VOLK_CORE_INVALID_BUTTON_EVENT_ID;
}

void Button::Tick()
{
    if (!_isStarted)
    {
        return;
    }

    const uint64_t currentMilliseconds =
        _platform.GetMilliseconds();

    if (
        !_isInterruptRegistered ||
        _hasPendingPinChange ||
        _candidatePinLevel != _stablePinLevel
    )
    {
        _hasPendingPinChange = false;

        int32_t pinLevel = 0;
        if (
            _platform.ReadDigitalInput(
                _configuration.pin,
                pinLevel
            ) == VOLK_CORE_STATUS_OK
        )
        {
            ProcessPinLevel(pinLevel, currentMilliseconds);
        }
    }

    if (
        _isPressed &&
        _configuration.enable_long_press &&
        !_longPressWasReported &&
        currentMilliseconds - _pressStartedMilliseconds >=
            _configuration.long_press_milliseconds
    )
    {
        _longPressWasReported = true;
        DispatchEvent(VOLK_CORE_BUTTON_EVENT_LONG_PRESS);
    }

    const VolkCoreButtonStateDefinition* const currentState =
        FindState(_currentStateId);
    if (currentState != nullptr && currentState->on_tick != nullptr)
    {
        currentState->on_tick(
            currentState->context,
            _publicHandle,
            currentMilliseconds
        );
    }

    ApplyPendingState();
}

bool Button::IsPressed() const
{
    return _isPressed;
}

void Button::SetPublicHandle(VolkCoreButton* publicHandle)
{
    _publicHandle = publicHandle;
}

VolkCoreStatus Button::ConfigureStateGraph(
    const VolkCoreButtonStateGraphConfiguration& configuration
)
{
    if (_isStarted)
    {
        return VOLK_CORE_STATUS_ALREADY_INITIALIZED;
    }

    if (
        configuration.state_definitions == nullptr ||
        configuration.state_definitions_count == 0 ||
        (
            configuration.transitions_count > 0 &&
            configuration.transitions == nullptr
        )
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    const auto containsConfigurationState =
        [&configuration](VolkCoreButtonStateId stateId)
        {
            for (
                std::size_t i = 0;
                i < configuration.state_definitions_count;
                ++i
            )
            {
                if (
                    configuration.state_definitions[i].state_id ==
                    stateId
                )
                {
                    return true;
                }
            }

            return false;
        };

    for (
        std::size_t i = 0;
        i < configuration.state_definitions_count;
        ++i
    )
    {
        const VolkCoreButtonStateId stateId =
            configuration.state_definitions[i].state_id;
        if (stateId == VOLK_CORE_INVALID_BUTTON_STATE_ID)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        for (
            std::size_t j = i + 1;
            j < configuration.state_definitions_count;
            ++j
        )
        {
            if (
                configuration.state_definitions[j].state_id ==
                stateId
            )
            {
                return VOLK_CORE_STATUS_INVALID_ARGUMENT;
            }
        }
    }

    if (!containsConfigurationState(configuration.start_state_id))
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    for (
        std::size_t i = 0;
        i < configuration.transitions_count;
        ++i
    )
    {
        const VolkCoreButtonStateTransition& transition =
            configuration.transitions[i];

        if (
            !containsConfigurationState(
                transition.source_state_id
            ) ||
            !containsConfigurationState(
                transition.target_state_id
            )
        )
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        for (
            std::size_t j = i + 1;
            j < configuration.transitions_count;
            ++j
        )
        {
            const VolkCoreButtonStateTransition& otherTransition =
                configuration.transitions[j];
            if (
                otherTransition.source_state_id ==
                    transition.source_state_id &&
                otherTransition.event_id == transition.event_id
            )
            {
                return VOLK_CORE_STATUS_INVALID_ARGUMENT;
            }
        }
    }

    _stateDefinitions.assign(
        configuration.state_definitions,
        configuration.state_definitions +
            configuration.state_definitions_count
    );
    if (configuration.transitions_count == 0)
    {
        _transitions.clear();
    }
    else
    {
        _transitions.assign(
            configuration.transitions,
            configuration.transitions +
                configuration.transitions_count
        );
    }
    _startStateId = configuration.start_state_id;
    _currentStateId = VOLK_CORE_INVALID_BUTTON_STATE_ID;
    _pendingStateId = VOLK_CORE_INVALID_BUTTON_STATE_ID;
    _currentEventId = VOLK_CORE_INVALID_BUTTON_EVENT_ID;
    _hasPendingState = false;
    return VOLK_CORE_STATUS_OK;
}

bool Button::SetState(VolkCoreButtonStateId stateId)
{
    if (!ContainsState(stateId))
    {
        return false;
    }

    _pendingStateId = stateId;
    _hasPendingState = true;
    return true;
}

bool Button::RequestEvent(VolkCoreButtonEventId eventId)
{
    if (_currentStateId == VOLK_CORE_INVALID_BUTTON_STATE_ID)
    {
        return false;
    }

    for (
        const VolkCoreButtonStateTransition& transition :
        _transitions
    )
    {
        if (
            transition.source_state_id == _currentStateId &&
            transition.event_id == eventId
        )
        {
            _currentEventId = eventId;
            return SetState(transition.target_state_id);
        }
    }

    return false;
}

VolkCoreButtonStateId Button::GetCurrentStateId() const
{
    return _currentStateId;
}

VolkCoreButtonEventId Button::GetCurrentEventId() const
{
    return _currentEventId;
}

void Button::OnPinChanged(void* context)
{
    if (context == nullptr)
    {
        return;
    }

    Button* const instance = static_cast<Button*>(context);
    instance->CapturePinChange();
}

void Button::CapturePinChange()
{
    _hasPendingPinChange = true;
}

void Button::ProcessPinLevel(
    int32_t pinLevel,
    uint64_t currentMilliseconds
)
{
    if (pinLevel != _candidatePinLevel)
    {
        _candidatePinLevel = pinLevel;
        _candidateSinceMilliseconds = currentMilliseconds;
        return;
    }

    if (pinLevel == _stablePinLevel)
    {
        return;
    }

    if (
        currentMilliseconds - _candidateSinceMilliseconds <
        _configuration.debounce_milliseconds
    )
    {
        return;
    }

    ApplyStableLevel(pinLevel, currentMilliseconds);
}

void Button::ApplyStableLevel(
    int32_t pinLevel,
    uint64_t currentMilliseconds
)
{
    _stablePinLevel = pinLevel;
    const bool wasPressed = _isPressed;
    _isPressed =
        pinLevel == _configuration.pressed_level;

    if (!wasPressed && _isPressed)
    {
        _pressStartedMilliseconds = currentMilliseconds;
        _longPressWasReported = false;
        DispatchEvent(VOLK_CORE_BUTTON_EVENT_PRESSED);
        return;
    }

    if (wasPressed && !_isPressed)
    {
        if (!_longPressWasReported)
        {
            DispatchEvent(VOLK_CORE_BUTTON_EVENT_SHORT_PRESS);
        }

        DispatchEvent(VOLK_CORE_BUTTON_EVENT_RELEASED);
    }
}

void Button::DispatchEvent(VolkCoreButtonEvent event)
{
    RequestEvent(static_cast<VolkCoreButtonEventId>(event));

    if (_subscription.callback == nullptr)
    {
        return;
    }

    _subscription.callback(_subscription.context, event);
}

bool Button::ContainsState(
    VolkCoreButtonStateId stateId
) const
{
    return FindState(stateId) != nullptr;
}

const VolkCoreButtonStateDefinition* Button::FindState(
    VolkCoreButtonStateId stateId
) const
{
    for (
        const VolkCoreButtonStateDefinition& stateDefinition :
        _stateDefinitions
    )
    {
        if (stateDefinition.state_id == stateId)
        {
            return &stateDefinition;
        }
    }

    return nullptr;
}

void Button::ApplyPendingState()
{
    if (!_hasPendingState)
    {
        return;
    }

    const VolkCoreButtonStateId nextStateId = _pendingStateId;
    const VolkCoreButtonStateDefinition* const nextState =
        FindState(nextStateId);
    if (nextState == nullptr)
    {
        _hasPendingState = false;
        _pendingStateId = VOLK_CORE_INVALID_BUTTON_STATE_ID;
        return;
    }

    _pendingStateId = VOLK_CORE_INVALID_BUTTON_STATE_ID;
    _hasPendingState = false;

    const VolkCoreButtonStateDefinition* const currentState =
        FindState(_currentStateId);
    if (currentState != nullptr && currentState->on_exit != nullptr)
    {
        currentState->on_exit(
            currentState->context,
            _publicHandle
        );
    }

    _currentStateId = nextStateId;

    if (nextState->on_enter != nullptr)
    {
        nextState->on_enter(
            nextState->context,
            _publicHandle
        );
    }
}
