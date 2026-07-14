#pragma once

#include <Arduino.h>
#include <memory>
#include <Input/ButtonStateMachine/ButtonState.h>

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

class ButtonStateMachine
{
public:
    using Callback = void (*)(ButtonStateMachine& button);

    ButtonStateMachine(
        byte pin,
        Callback onStateChanged,
        byte pinModeValue = INPUT_PULLUP,
        byte pressedPinLevel = HIGH
        #if !defined(ESP32)
        ,byte interruptSlot
        #endif
    );

    ~ButtonStateMachine();

    void Begin(std::unique_ptr<ButtonState> startState);
    void End();
    void Tick();
    void SetState(std::unique_ptr<ButtonState> nextState);
    bool IsPressed() {return _isPressed;}
    ButtonState* GetCurrentState() {return _currentState.get();}

private:

#if defined(ESP32)
    static void IRAM_ATTR OnPinVoltageChangedInterrupt(void* context);
#else
    static void IRAM_ATTR OnPinVoltageChangedInterrupt();
    static constexpr byte InterruptSlotCount = 4;

    static ButtonStateMachine*
        _interruptInstances[InterruptSlotCount];

    static void OnInterruptSlot0();
    static void OnInterruptSlot1();
    static void OnInterruptSlot2();
    static void OnInterruptSlot3();

    static void DispatchInterrupt(byte interruptSlot);

    byte _interruptSlot;
#endif

    void IRAM_ATTR CaptureVoltageChangeFromInterrupt();
    void IRAM_ATTR CaptureRisingVoltageInterrupt();
    void IRAM_ATTR CaptureFallingVoltageInterrupt();

    void ProcessPendingInterrupt();
    bool IsPressedPinLevel(int pinLevel) const;
    unsigned long GetHoldMilliseconds() const;
    void ApplyPendingState();

private:
    byte _pin;
    byte _pinModeValue;
    byte _pressedPinLevel;

    Callback _onStateChanged;

    volatile bool _hasPendingInterrupt = false;
    volatile int _interruptedPinLevel = LOW;
    volatile unsigned long _lastInterruptMicroseconds = 0;

    bool _isStarted = false;
    bool _isPressed = false;

    ButtonLocalData _data;
    std::unique_ptr<ButtonState> _currentState;
    std::unique_ptr<ButtonState> _pendingState;
};
