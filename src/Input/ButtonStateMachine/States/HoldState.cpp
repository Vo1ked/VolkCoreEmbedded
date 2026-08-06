#include <Input/ButtonStateMachine/States/HoldState.h>

#include <Input/ButtonStateMachine/ButtonStateMachine.h>

HoldState::HoldState(
    ButtonStateMachine& button_state_machine_arg,
    uint64_t debounce_milliseconds_arg)
    : ButtonState(button_state_machine_arg),
      debounce_milliseconds(debounce_milliseconds_arg)
{
}

void HoldState::tick(uint64_t current_milliseconds)
{
    if (button_state_machine.is_pressed())
    {
        return;
    }

    if (
        current_milliseconds - data.last_click_start_milliseconds >=
        debounce_milliseconds)
    {
        request_transition(button_event_ids::released);
    }
}

const char* HoldState::get_name() const
{
    return "Hold State";
}
