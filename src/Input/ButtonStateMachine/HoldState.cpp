#include <Input/ButtonStateMachine.h>
#include <Input/HoldState.h>

HoldState::HoldState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void HoldState::Enter()
{
    _buttonStateMachine.InvokeHoldCallback();
}

void HoldState::OnReleased()
{
    _buttonStateMachine.TransitionToReleaseState();
}
