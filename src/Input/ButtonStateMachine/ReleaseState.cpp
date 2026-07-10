#include <Input/ButtonStateMachine.h>
#include <Input/ReleaseState.h>

ReleaseState::ReleaseState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void ReleaseState::Enter()
{
    _buttonStateMachine.InvokeReleaseCallback();
}

void ReleaseState::OnPressed()
{
    _buttonStateMachine.TransitionToStartPressState();
}
