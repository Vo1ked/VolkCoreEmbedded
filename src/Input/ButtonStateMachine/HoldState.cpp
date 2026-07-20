#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/HoldState.h>

HoldState::HoldState(ButtonStateMachine& buttonStateMachine, unsigned long debounce = 20)
    : ButtonState(buttonStateMachine),_debounce(debounce){}

void HoldState::Enter()
{
}

