#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class StartPressState : public ButtonState
{
public:
    explicit StartPressState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    void Exit() override;
    void Tick(unsigned long currentMilliseconds) override;
    void SetLocalData(ButtonLocalData& data) override;
    char* StartPressState::GetName() const override
    {
        return "StartPressState";
    }
private:
};
