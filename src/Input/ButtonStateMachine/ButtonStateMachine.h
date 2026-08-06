#pragma once

#include <Arduino.h>
#include <memory>

#include <Input/ButtonStateMachine/ButtonLocalData.h>
#include <Input/ButtonStateMachine/ButtonConfig.h>
#include <Input/ButtonStateMachine/ButtonStateTypes.h>
#include <Subscriptions/Subscriptions.hpp>

#ifndef IRAM_ATTR
#define IRAM_ATTR
#endif

class ButtonState;

class ButtonStateMachine
{
public:
    ButtonStateMachine(
        byte pin_arg,
        byte pin_mode_value_arg = INPUT_PULLUP,
        byte pressed_pin_level_arg = HIGH
        #if !defined(ESP32)
        , byte interrupt_slot_arg = 0
        #endif
    );

    ~ButtonStateMachine();

    ButtonStateMachine(const ButtonStateMachine&) = delete;
    ButtonStateMachine& operator=(const ButtonStateMachine&) = delete;

    bool begin(const ButtonConfig& configuration);

    void end();
    void tick();

    bool set_state(ButtonStateId state_id);
    bool request_transition(ButtonEventId event_id);

    bool is_pressed() const;
    ButtonStateId get_current_state_id() const { return current_state_id;}
    ButtonState* get_current_state() {return current_state;};
    ButtonEventId get_current_event_id() {return current_event_id;};
    const ButtonState* get_current_state() const {return current_state;};

private:
    friend class ButtonState;

    bool begin_graph(
        ButtonStateGraph&& state_graph_arg,
        ButtonStateId start_state_id,
        ButtonSubscription callback
    );

    bool register_interrupt();
    void unregister_interrupt();
    void IRAM_ATTR capture_pin_change_from_interrupt();
    void process_pending_interrupt();
    bool is_pressed_pin_level(int pin_level) const;
    void apply_pending_state();
    ButtonLocalData& get_local_data();

    #if defined(ESP32)
    static void IRAM_ATTR on_pin_voltage_changed_interrupt(void* context);
    #else
    static constexpr byte interrupt_slot_count = 4;

    static ButtonStateMachine*
        s_interrupt_instances[interrupt_slot_count];

    static void on_interrupt_slot_0();
    static void on_interrupt_slot_1();
    static void on_interrupt_slot_2();
    static void on_interrupt_slot_3();
    static void dispatch_interrupt(byte interrupt_slot);
    #endif

    byte pin;
    byte pin_mode_value;
    byte pressed_pin_level;

    #if !defined(ESP32)
    byte interrupt_slot;
    #endif

    ButtonSubscription subscription;

    volatile bool has_pending_interrupt = false;
    volatile int interrupted_pin_level = LOW;
    volatile unsigned long last_interrupt_microseconds = 0;

    bool is_started = false;
    bool is_pressed_flag = false;
    bool has_pending_state = false;

    ButtonLocalData data;
    std::unique_ptr<ButtonStateGraph> state_graph;
    ButtonState* current_state = nullptr;
    ButtonStateId current_state_id = invalid_button_state_id;
    ButtonStateId pending_state_id = invalid_button_state_id;
    ButtonEventId current_event_id;
};
