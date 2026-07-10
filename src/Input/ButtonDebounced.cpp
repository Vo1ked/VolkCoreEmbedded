#include <Input/ButtonDebounced.h>

ButtonDebounced* ButtonDebounced::_instance = nullptr;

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

    _isPressed = digitalRead(_pin) == HIGH;
    _lastRawPressed = _isPressed;
    _isDebounceWaiting = false;

    _instance = this;
}

void ButtonDebounced::Tick()
{
    bool currentRawPressed = digitalRead(_pin) == HIGH;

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
        OnDebounceFinished,
        "Button Debounce");
}

void ButtonDebounced::OnDebounceFinished()
{
    if (_instance == nullptr)
    {
        return;
    }

    _instance->CheckDebouncedState();
}

void ButtonDebounced::CheckDebouncedState()
{
    _isDebounceWaiting = false;

    bool currentPressed = digitalRead(_pin) == HIGH;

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