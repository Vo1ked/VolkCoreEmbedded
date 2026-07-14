#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class NoPressState: public ButtonState
{
public:
    explicit NoPressState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    void Exit() override;
    void Tick(unsigned long currentMilliseconds) override;
    char* NoPressState::GetName() const override
    {
        return "NoPressState";
    }
private:
};