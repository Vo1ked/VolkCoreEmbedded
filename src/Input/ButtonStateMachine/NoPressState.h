#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class NoPressState: public ButtonState
{
public:
    explicit NoPressState(ButtonStateMachine& buttonStateMachine,ButtonState& nextState);

    void Enter() override;
    void Exit() override;
    void Tick(unsigned long currentMilliseconds) override;
    void SetLocalData(ButtonLocalData& data) override;
    char* NoPressState::GetName() const override
    {
        return "No Press State";
    }
private:
    ButtonState _nextState;
};