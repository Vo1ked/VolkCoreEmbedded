#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

template<typename NextStateType>
class NoPressState: public ButtonState
{
public:
    explicit NoPressState(ButtonStateMachine& buttonStateMachine);{
        static_assert(
            std::is_base_of<ButtonState, NextStateType>::value,
            "NextStateType must inherit from ButtonState"
        );
    }

void NoPressState::Tick(unsigned long currentMilliseconds){
    if (_buttonStateMachine.IsPressed())
    {
        _buttonStateMachine.SetState(std::make_unique<NextStateType>(_buttonStateMachine));
    }
    
}
    const char* NoPressState::GetName() const override
    {
        return "No Press State";
    }
};