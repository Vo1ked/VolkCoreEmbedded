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

    _isStarted = false;
    _isInterruptRegistered = false;
    _hasPendingPinChange = false;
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
        Notify(VOLK_CORE_BUTTON_EVENT_LONG_PRESS);
    }
}

bool Button::IsPressed() const
{
    return _isPressed;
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
        Notify(VOLK_CORE_BUTTON_EVENT_PRESSED);
        return;
    }

    if (wasPressed && !_isPressed)
    {
        if (!_longPressWasReported)
        {
            Notify(VOLK_CORE_BUTTON_EVENT_SHORT_PRESS);
        }

        Notify(VOLK_CORE_BUTTON_EVENT_RELEASED);
    }
}

void Button::Notify(VolkCoreButtonEvent event) const
{
    if (_subscription.callback == nullptr)
    {
        return;
    }

    _subscription.callback(_subscription.context, event);
}
