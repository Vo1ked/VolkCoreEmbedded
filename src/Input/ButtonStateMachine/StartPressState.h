#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class StartPressState final : public ButtonState
{
public:
    explicit StartPressState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    const char* GetName() const override;
};
