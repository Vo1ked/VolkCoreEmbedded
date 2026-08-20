#pragma once

#include "volk_core/input/button_state.h"

class StartPressState final : public ButtonState
{
public:
    explicit StartPressState(ButtonStateMachine& button_state_machine_arg);

    void enter() override;
    const char* get_name() const override;
};
