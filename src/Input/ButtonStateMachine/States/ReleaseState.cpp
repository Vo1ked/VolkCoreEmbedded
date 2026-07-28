#include <Input/ButtonStateMachine/States/ReleaseState.h>

ReleaseState::ReleaseState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void ReleaseState::Enter()
{
    RequestTransition(ButtonEventIds::Completed);
}

const char* ReleaseState::GetName() const
{
    return "Release State";
}
