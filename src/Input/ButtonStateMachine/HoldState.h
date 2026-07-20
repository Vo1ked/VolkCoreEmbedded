#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class HoldState : public ButtonState
{
public:
    explicit HoldState(ButtonStateMachine& buttonStateMachine,unsigned long debounce = 20);

    void Enter() override;
    void Exit() override;
    void Tick(unsigned long currentMilliseconds) override;
    char* HoldState::GetName() const override
    {
        return "Hold State";
    }
private:
    unsigned long _debounce;


};