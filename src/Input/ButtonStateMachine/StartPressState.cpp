#include <Arduino.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/StartPressState.h>
#include <Input/ButtonStateMachine/HoldState.h>

StartPressState::StartPressState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void StartPressState::Enter(){
    _data.totalClickCount++;
    _data.lastClickStartMiliseconds = millis();
}
void StartPressState::Tick(unsigned long currentMilliseconds){
    _buttonStateMachine.SetState(std::make_unique<HoldState>(_buttonStateMachine));
}

