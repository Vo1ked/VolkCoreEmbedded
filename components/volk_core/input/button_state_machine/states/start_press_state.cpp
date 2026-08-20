#include "volk_core/input/states/start_press_state.h"

#include "volk_core/input/button_state_machine.h"

StartPressState::StartPressState(ButtonStateMachine& button_state_machine_arg)
    : ButtonState(button_state_machine_arg)
{
}

void StartPressState::enter()
{
    ++data.total_click_count;
    data.last_click_start_milliseconds = button_state_machine.get_current_milliseconds();
    request_transition(button_event_ids::completed);
}

const char* StartPressState::get_name() const
{
    return "Start Press State";
}
