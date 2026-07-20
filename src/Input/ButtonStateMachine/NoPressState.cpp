#include <Arduino.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/NoPressState.h>
#include <Input/ButtonStateMachine/StartPressState.h>
#include <memory>

NoPressState::NoPressState(ButtonStateMachine& buttonStateMachine,ButtonState& state)
    : ButtonState(buttonStateMachine),_nextState(state){ }

void NoPressState::Enter(){}
void NoPressState::Exit(){
    ButtonState:Exit();
}

void NoPressState::Tick(unsigned long currentMilliseconds){
    if (_buttonStateMachine.IsPressed())
    {
        _buttonStateMachine.SetState(std::make_unique<StartPressState>(_buttonStateMachine));
    }
    
}