#pragma once

#include <Input/ButtonState.h>

class ReleaseState final : public ButtonState
{
public:
    explicit ReleaseState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    void OnPressed() override;
};
