#pragma once

#include <Input/ButtonState.h>

class HoldState final : public ButtonState
{
public:
    explicit HoldState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    void OnReleased() override;
};
