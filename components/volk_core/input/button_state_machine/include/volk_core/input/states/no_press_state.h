#pragma once

#include "volk_core/input/button_state.h"

class NoPressState final : public ButtonState
{
public:
    explicit NoPressState(ButtonStateMachine& button_state_machine_arg);

    void tick(uint64_t current_milliseconds) override;
    const char* get_name() const override;
};
