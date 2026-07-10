#pragma once

#include <Arduino.h>
#include <Timing/AsyncDelay.h>

class ButtonDebounced
{
public:
    using Callback = void (*)();

    ButtonDebounced(
        AsyncDelay& asyncDelay,
        byte pin,
        Callback onPressed,
        Callback onReleased = nullptr,
        byte pinModeValue = INPUT_PULLUP,
        unsigned long debounceMilliseconds = 30);

    void Tick();
    bool IsPressed() const { return _isPressed; }

private:
    static void OnDebounceFinished();
    void CheckDebouncedState();

private:
    static ButtonDebounced* _instance;

    AsyncDelay& _asyncDelay;

    byte _pin;
    byte _pinModeValue;

    unsigned long _debounceMilliseconds;

    Callback _onPressed;
    Callback _onReleased;

    volatile bool _isPressed = false;
    bool _lastRawPressed = false;
    bool _isDebounceWaiting = false;
};