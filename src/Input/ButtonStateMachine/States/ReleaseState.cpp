#include <Input/ButtonStateMachine/States/ReleaseState.h>

ReleaseState::ReleaseState(ButtonStateMachine& button_state_machine_arg)
    : ButtonState(button_state_machine_arg)
{
}

void ReleaseState::enter()
{
    request_transition(button_event_ids::completed);
}

const char* ReleaseState::get_name() const
{
    return "Release State";
}
