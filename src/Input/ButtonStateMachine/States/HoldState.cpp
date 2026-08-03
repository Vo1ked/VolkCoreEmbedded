#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/States/HoldState.h>

HoldState::HoldState(
    ButtonStateMachine& button_state_machine_arg,
    unsigned long debounce_milliseconds_arg)
    : ButtonState(button_state_machine_arg),
      debounce_milliseconds(debounce_milliseconds_arg){ }

void HoldState::tick(unsigned long current_milliseconds)
{
    if (button_state_machine.is_pressed())
    {
        return;
    }

    if (
        current_milliseconds - data.last_click_start_milliseconds >=
        debounce_milliseconds
    )
    {
        request_transition(button_event_ids::released);
    }
}

const char* HoldState::get_name() const
{
    return "Hold State";
}
