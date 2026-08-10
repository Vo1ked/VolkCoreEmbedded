#pragma once

#include "../../../../../button_state_machine/include/Input/ButtonStateMachine/ButtonState.h"

class StartPressState final : public ButtonState
{
public:
    explicit StartPressState(ButtonStateMachine& button_state_machine_arg);

    void enter() override;
    const char* get_name() const override;
};
