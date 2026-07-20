#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

template<typename NextStateType>
class HoldState : public ButtonState
{
public:
    explicit HoldState(ButtonStateMachine& buttonStateMachine,unsigned long debounce = 20){
        _debounce = debounce;
    }

    void HoldState::Enter

    void HoldState::Tick(unsigned long currentMilliseconds) override{
        _miliseconsPass = millis() - _data.lastClickStartMiliseconds;
        if (!_buttonStateMachine.IsPressed && _miliseconsPass >= _debounce)
        {
            _buttonStateMachine.SetState(std::make_unique<NextStateType>(_buttonStateMachine));
        }
        
    }
    char* HoldState::GetName() const override
    {
        return "Hold State";
    }
private:
    unsigned long _debounce;
    unsigned long _miliseconsPass = 0;

};