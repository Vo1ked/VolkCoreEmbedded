#include <Input/ButtonStateMachine/ReleaseState.h>

ReleaseState::ReleaseState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void ReleaseState::Enter()
{
    RequestTransition(ButtonStateEventIds::Completed);
}

const char* ReleaseState::GetName() const
{
    return "Release State";
}
