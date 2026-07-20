#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

template<typename NextStateType>
class StartPressState : public ButtonState
{
public:
    explicit StartPressState(ButtonStateMachine& buttonStateMachine);

    void Enter() override{
        _data.totalClickCount++;
        _data.lastClickStartMiliseconds = millis();
    }
    void StartPressState::Tick(unsigned long currentMilliseconds) override{
        _buttonStateMachine.SetState(std::make_unique<NextStateType>(_buttonStateMachine));
    }
    const char* StartPressState::GetName() const override
    {
        return "Start Press State";
    }
private:
};
