#pragma once

#include <Arduino.h>
#include <memory>

#include <Input/ButtonStateMachine/ButtonLocalData.h>
#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/ButtonStateTypes.h>

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

struct ButtonSubscription;

class ButtonStateMachine
{
public:
    ButtonStateMachine(
        byte pin,
        byte pinModeValue = INPUT_PULLUP,
        byte pressedPinLevel = HIGH
        #if !defined(ESP32)
        , byte interruptSlot = 0
        #endif
    );

    ~ButtonStateMachine();

    ButtonStateMachine(const ButtonStateMachine&) = delete;
    ButtonStateMachine& operator=(const ButtonStateMachine&) = delete;

    bool Begin();
    bool Begin(const ButtonSubscription& onStateChanged);
    bool Begin(const DefaultButtonStateConfiguration& configuration);
    bool Begin(
        const DefaultButtonStateConfiguration& configuration,
        const ButtonSubscription& onStateChanged
    );
    bool Begin(
        ButtonStateGraph&& stateGraph,
        ButtonStateId startStateId
    );
    bool Begin(
        ButtonStateGraph&& stateGraph,
        ButtonStateId startStateId,
        const ButtonSubscription& onStateChanged
    );

    void End();
    void Tick();

    bool SetState(ButtonStateId stateId);
    bool RequestTransition(ButtonStateEventId eventId);

    bool IsPressed() const;
    ButtonStateId GetCurrentStateId() const;
    ButtonState* GetCurrentState();
    const ButtonState* GetCurrentState() const;

private:
    friend class ButtonState;

    using StateChangedCallback = void (*)(
        void* context,
        ButtonStateMachine& buttonStateMachine
    );

    bool BeginDefault(
        const DefaultButtonStateConfiguration& configuration,
        void* callbackContext,
        StateChangedCallback callback
    );
    bool BeginGraph(
        ButtonStateGraph&& stateGraph,
        ButtonStateId startStateId,
        void* callbackContext,
        StateChangedCallback callback
    );

    bool RegisterInterrupt();
    void UnregisterInterrupt();
    void IRAM_ATTR CapturePinChangeFromInterrupt();
    void ProcessPendingInterrupt();
    bool IsPressedPinLevel(int pinLevel) const;
    void ApplyPendingState();
    ButtonLocalData& GetLocalData();

    #if defined(ESP32)
    static void IRAM_ATTR OnPinVoltageChangedInterrupt(void* context);
    #else
    static constexpr byte InterruptSlotCount = 4;

    static ButtonStateMachine*
        _interruptInstances[InterruptSlotCount];

    static void OnInterruptSlot0();
    static void OnInterruptSlot1();
    static void OnInterruptSlot2();
    static void OnInterruptSlot3();
    static void DispatchInterrupt(byte interruptSlot);
    #endif

    byte _pin;
    byte _pinModeValue;
    byte _pressedPinLevel;

    #if !defined(ESP32)
    byte _interruptSlot;
    #endif

    void* _stateChangedContext = nullptr;
    StateChangedCallback _stateChangedCallback = nullptr;

    volatile bool _hasPendingInterrupt = false;
    volatile int _interruptedPinLevel = LOW;
    volatile unsigned long _lastInterruptMicroseconds = 0;

    bool _isStarted = false;
    bool _isPressed = false;
    bool _hasPendingState = false;

    ButtonLocalData _data;
    std::unique_ptr<ButtonStateGraph> _stateGraph;
    ButtonState* _currentState = nullptr;
    ButtonStateId _currentStateId = InvalidButtonStateId;
    ButtonStateId _pendingStateId = InvalidButtonStateId;
};

#include <Events/Events.h>
