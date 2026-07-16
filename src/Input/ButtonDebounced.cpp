#include <Input/ButtonDebounced.h>
#include <Timing/AsyncDelay.h>


ButtonDebounced::ButtonDebounced(
    AsyncDelay& asyncDelay,
    byte pin,
    Callback onPressed,
    Callback onReleased,
    byte pinModeValue,
    unsigned long debounceMilliseconds)
    : _asyncDelay(asyncDelay)
{
    _pin = pin;
    _pinModeValue = pinModeValue;
    _debounceMilliseconds = debounceMilliseconds;

    _onPressed = onPressed;
    _onReleased = onReleased;

    pinMode(_pin, _pinModeValue);

    _isPressed = digitalRead(_pin) == LOW;
    _lastRawPressed = _isPressed;
    _isDebounceWaiting = false;
}

void ButtonDebounced::Tick()
{
    bool currentRawPressed = digitalRead(_pin) == LOW;

    if (currentRawPressed == _lastRawPressed)
    {
        return;
    }

    _lastRawPressed = currentRawPressed;

    if (_isDebounceWaiting)
    {
        return;
    }

    _isDebounceWaiting = true;

    _asyncDelay.Once(
        _debounceMilliseconds,
        AsyncDelay::Subscription{OnDebounceFinished,this},
        "Button Debounce");
}

void ButtonDebounced::OnDebounceFinished(void* context)
{
    ButtonDebounced* instance = static_cast<ButtonDebounced*>(context);
    instance->CheckDebouncedState();
}
void ButtonDebounced::CheckDebouncedState()
{
    _isDebounceWaiting = false;
    bool currentPressed = digitalRead(_pin) == LOW;
    if (currentPressed == _isPressed)
    {
        return;
    }
    _isPressed = currentPressed;
    if (_isPressed)
    {
        if (_onPressed != nullptr)
        {
            _onPressed();
        }
    }
    else
    {
        if (_onReleased != nullptr)
        {
            _onReleased();
        }
    }
}