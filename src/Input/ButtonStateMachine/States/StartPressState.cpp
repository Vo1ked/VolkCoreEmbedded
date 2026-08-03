#include <Arduino.h>

#include <Input/ButtonStateMachine/States/StartPressState.h>

StartPressState::StartPressState(ButtonStateMachine& button_state_machine_arg)
    : ButtonState(button_state_machine_arg)
{
}

void StartPressState::enter()
{
    ++data.total_click_count;
    data.last_click_start_milliseconds = millis();
    request_transition(button_event_ids::completed);
}

const char* StartPressState::get_name() const
{
    return "Start Press State";
}
