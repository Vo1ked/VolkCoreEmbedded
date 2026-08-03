#include <Input/ButtonStateMachine/ButtonStateMachine.h>

#include <utility>

#include <Input/ButtonStateMachine/ButtonConfig.h>
#include <Input/ButtonStateMachine/ButtonStateGraph.h>

ButtonStateMachine::ButtonStateMachine(
    byte pin_arg,
    byte pin_mode_value_arg,
    byte pressed_pin_level_arg
    #if !defined(ESP32)
    , byte interrupt_slot_arg
    #endif
)
    : pin(pin_arg),
      pin_mode_value(pin_mode_value_arg),
      pressed_pin_level(pressed_pin_level_arg)
      #if !defined(ESP32)
      , interrupt_slot(interrupt_slot_arg)
      #endif
{
}

ButtonStateMachine::~ButtonStateMachine()
{
    end();
}

#if !defined(ESP32)
ButtonStateMachine*
ButtonStateMachine::s_interrupt_instances[interrupt_slot_count] =
{
    nullptr,
    nullptr,
    nullptr,
    nullptr
};

void ButtonStateMachine::dispatch_interrupt(byte interrupt_slot)
{
    ButtonStateMachine* button_state_machine =
        s_interrupt_instances[interrupt_slot];

    if (button_state_machine != nullptr)
    {
        button_state_machine->capture_pin_change_from_interrupt();
    }
}

void ButtonStateMachine::on_interrupt_slot_0()
{
    dispatch_interrupt(0);
}

void ButtonStateMachine::on_interrupt_slot_1()
{
    dispatch_interrupt(1);
}

void ButtonStateMachine::on_interrupt_slot_2()
{
    dispatch_interrupt(2);
}

void ButtonStateMachine::on_interrupt_slot_3()
{
    dispatch_interrupt(3);
}
#endif

bool ButtonStateMachine::begin(
    const ButtonConfig& configuration
)
{
    ButtonStateGraph state_graph_value =
        configuration.create_state_graph(*this);

    return begin_graph(
        std::move(state_graph_value),
        configuration.get_start_state_id(),
        configuration.get_subscription()
    );
}

bool ButtonStateMachine::begin_graph(
    ButtonStateGraph&& state_graph_arg,
    ButtonStateId start_state_id,
    ButtonSubscription callback
)
{
    if (
        is_started ||
        !state_graph_arg.belongs_to(*this) ||
        !state_graph_arg.contains_state(start_state_id)
    )
    {
        return false;
    }

    pinMode(pin, pin_mode_value);

    state_graph = std::make_unique<ButtonStateGraph>(
        std::move(state_graph_arg)
    );
    subscription = callback;
    is_pressed_flag = is_pressed_pin_level(digitalRead(pin));
    has_pending_interrupt = false;
    has_pending_state = false;
    current_state = nullptr;
    current_state_id = invalid_button_state_id;
    pending_state_id = invalid_button_state_id;

    if (!register_interrupt())
    {
        state_graph.reset();
        subscription = ButtonSubscription();
        return false;
    }

    is_started = true;
    set_state(start_state_id);
    apply_pending_state();
    return true;
}

void ButtonStateMachine::end()
{
    if (!is_started)
    {
        return;
    }

    unregister_interrupt();

    is_started = false;
    has_pending_interrupt = false;
    has_pending_state = false;
    current_state = nullptr;
    current_state_id = invalid_button_state_id;
    pending_state_id = invalid_button_state_id;
    subscription = ButtonSubscription();
    state_graph.reset();
}

void ButtonStateMachine::tick()
{
    if (!is_started)
    {
        return;
    }

    process_pending_interrupt();

    if (current_state != nullptr)
    {
        current_state->tick(millis());
    }

    apply_pending_state();
}

bool ButtonStateMachine::set_state(ButtonStateId state_id)
{
    if (
        state_graph == nullptr ||
        !state_graph->contains_state(state_id)
    )
    {
        return false;
    }

    pending_state_id = state_id;
    has_pending_state = true;
    return true;
}

bool ButtonStateMachine::request_transition(
    ButtonEventId event_id
)
{
    if (
        state_graph == nullptr ||
        current_state_id == invalid_button_state_id
    )
    {
        return false;
    }

    ButtonStateId target_state_id = invalid_button_state_id;

    if (
        !state_graph->try_get_target_state_id(
            current_state_id,
            event_id,
            target_state_id
        )
    )
    {
        return false;
    }
    current_event_id = event_id;
    if (subscription.callback != nullptr)
    {
        subscription.callback(subscription.context,*this);
    }
    
    return set_state(target_state_id);
}

bool ButtonStateMachine::is_pressed() const
{
    return is_pressed_flag;
}

bool ButtonStateMachine::register_interrupt()
{
    #if defined(ESP32)
    attachInterruptArg(
        digitalPinToInterrupt(pin),
        on_pin_voltage_changed_interrupt,
        this,
        CHANGE
    );
    #else
    if (
        interrupt_slot >= interrupt_slot_count ||
        (
            s_interrupt_instances[interrupt_slot] != nullptr &&
            s_interrupt_instances[interrupt_slot] != this
        )
    )
    {
        return false;
    }

    s_interrupt_instances[interrupt_slot] = this;

    switch (interrupt_slot)
    {
        case 0:
            attachInterrupt(0, on_interrupt_slot_0, CHANGE);
            break;

        case 1:
            attachInterrupt(1, on_interrupt_slot_1, CHANGE);
            break;

        case 2:
            attachInterrupt(2, on_interrupt_slot_2, CHANGE);
            break;

        case 3:
            attachInterrupt(3, on_interrupt_slot_3, CHANGE);
            break;
    }
    #endif

    return true;
}

void ButtonStateMachine::unregister_interrupt()
{
    #if defined(ESP32)
    detachInterrupt(digitalPinToInterrupt(pin));
    #else
    detachInterrupt(interrupt_slot);

    if (s_interrupt_instances[interrupt_slot] == this)
    {
        s_interrupt_instances[interrupt_slot] = nullptr;
    }
    #endif
}

#if defined(ESP32)
void IRAM_ATTR ButtonStateMachine::on_pin_voltage_changed_interrupt(
    void* context
)
{
    ButtonStateMachine* button_state_machine =
        static_cast<ButtonStateMachine*>(context);

    if (button_state_machine != nullptr)
    {
        button_state_machine->capture_pin_change_from_interrupt();
    }
}
#endif

void IRAM_ATTR ButtonStateMachine::capture_pin_change_from_interrupt()
{
    interrupted_pin_level = digitalRead(pin);
    last_interrupt_microseconds = micros();
    has_pending_interrupt = true;
}

void ButtonStateMachine::process_pending_interrupt()
{
    if (!has_pending_interrupt)
    {
        return;
    }

    noInterrupts();
    const unsigned long interrupt_microseconds =
        last_interrupt_microseconds;
    const int interrupted_pin_level_value = interrupted_pin_level;
    interrupts();

    const int stable_pin_level = digitalRead(pin);

    if (stable_pin_level != interrupted_pin_level_value)
    {
        return;
    }

    noInterrupts();

    if (last_interrupt_microseconds == interrupt_microseconds)
    {
        has_pending_interrupt = false;
    }

    interrupts();

    is_pressed_flag = is_pressed_pin_level(stable_pin_level);
}

bool ButtonStateMachine::is_pressed_pin_level(int pin_level) const
{
    return pin_level == pressed_pin_level;
}

void ButtonStateMachine::apply_pending_state()
{
    if (!has_pending_state || state_graph == nullptr)
    {
        return;
    }

    ButtonState* next_state =
        state_graph->find_state(pending_state_id);

    if (next_state == nullptr)
    {
        has_pending_state = false;
        pending_state_id = invalid_button_state_id;
        return;
    }

    if (current_state != nullptr)
    {
        current_state->exit();

        if (!current_state->can_be_disposed())
        {
            return;
        }
    }

    const ButtonStateId next_state_id = pending_state_id;
    has_pending_state = false;
    pending_state_id = invalid_button_state_id;
    current_state = next_state;
    current_state_id = next_state_id;

    current_state->prepare_for_enter();
    current_state->enter();
}

ButtonLocalData& ButtonStateMachine::get_local_data()
{
    return data;
}
