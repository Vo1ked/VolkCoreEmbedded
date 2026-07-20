#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class ReleaseState : public ButtonState
{
public:
    explicit ReleaseState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    void Exit() override;
    void Enter() override;
    void Tick(unsigned long currentMilliseconds) override;
    void SetLocalData(ButtonLocalData& data) override;
    char* ReleaseState::GetName() const override
    {
        return "Release State";
    }
};
