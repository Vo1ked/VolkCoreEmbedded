#include <Arduino.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/StartPressState.h>

StartPressState::StartPressState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void StartPressState::Enter(){}
void StartPressState::Exit(){}

void StartPressState::Tick(unsigned long currentMilliseconds){}

