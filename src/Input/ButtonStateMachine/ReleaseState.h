#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class ReleaseState : public ButtonState
{
public:
    explicit ReleaseState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
};
