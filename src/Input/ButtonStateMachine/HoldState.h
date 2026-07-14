#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class HoldState final : public ButtonState
{
public:
    explicit HoldState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
};
