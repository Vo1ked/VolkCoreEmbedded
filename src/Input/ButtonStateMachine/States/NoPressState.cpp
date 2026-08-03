#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/States/NoPressState.h>

NoPressState::NoPressState(ButtonStateMachine& button_state_machine_arg)
    : ButtonState(button_state_machine_arg)
{
}

void NoPressState::tick(unsigned long current_milliseconds)
{
    static_cast<void>(current_milliseconds);

    if (button_state_machine.is_pressed())
    {
        request_transition(button_event_ids::pressed);
    }
}

const char* NoPressState::get_name() const
{
    return "No Press State";
}
