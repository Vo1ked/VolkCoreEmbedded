#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class ReleaseState : public ButtonState
{
public:
    explicit ReleaseState(ButtonStateMachine& buttonStateMachine);

    void Tick(unsigned long currentMilliseconds) override;
    char* ReleaseState::GetName() const override
    {
        return "Release State";
    }
};
