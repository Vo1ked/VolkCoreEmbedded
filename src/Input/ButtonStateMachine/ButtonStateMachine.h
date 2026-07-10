#pragma once

#include <Arduino.h>
#include <Input/ButtonStateMachine/ButtonState.h>
#include <Input/ButtonStateMachine/HoldState.h>
#include <Input/ButtonStateMachine/ReleaseState.h>
#include <Input/ButtonStateMachine/StartPressState.h>

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

class ButtonStateMachine
{
public:
    using Callback = void (*)();

    ButtonStateMachine(
        byte pin,
        Callback onStartPress,
        Callback onHold,
        Callback onRelease,
        byte pinModeValue = INPUT_PULLUP,
        byte pressedPinLevel = LOW,
        unsigned long debounceMilliseconds = 30,
        unsigned long holdMilliseconds = 500);

    ~ButtonStateMachine();

    void Begin();
    void End();
    void Tick();
    bool IsPressed() const;

private:
    friend class StartPressState;
    friend class HoldState;
    friend class ReleaseState;

#if defined(ESP32)
    static void IRAM_ATTR OnPinVoltageChangedInterrupt(void* context);
#else
    static void IRAM_ATTR OnPinVoltageChangedInterrupt();
    static ButtonStateMachine* _interruptInstance;
#endif

    void IRAM_ATTR CaptureVoltageChangeFromInterrupt();
    void IRAM_ATTR CaptureRisingVoltageInterrupt();
    void IRAM_ATTR CaptureFallingVoltageInterrupt();

    void ProcessPendingInterrupt();
    bool IsPressedPinLevel(int pinLevel) const;

    void TransitionTo(ButtonState& nextState);
    void TransitionToStartPressState();
    void TransitionToHoldState();
    void TransitionToReleaseState();

    void InvokeStartPressCallback();
    void InvokeHoldCallback();
    void InvokeReleaseCallback();

    unsigned long GetHoldMilliseconds() const;

private:
    byte _pin;
    byte _pinModeValue;
    byte _pressedPinLevel;

    unsigned long _debounceMicroseconds;
    unsigned long _holdMilliseconds;

    Callback _onStartPress;
    Callback _onHold;
    Callback _onRelease;

    volatile bool _hasPendingInterrupt = false;
    volatile int _interruptedPinLevel = LOW;
    volatile unsigned long _lastInterruptMicroseconds = 0;

    bool _isBegun = false;
    bool _isPressed = false;

    StartPressState _startPressState;
    HoldState _holdState;
    ReleaseState _releaseState;
    ButtonState* _currentState = nullptr;
};
