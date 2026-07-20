#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class ReleaseState final : public ButtonState
{
public:
    explicit ReleaseState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    const char* GetName() const override;
};
