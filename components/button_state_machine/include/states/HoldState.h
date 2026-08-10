#pragma once

#include <stdint.h>

#include "../../../../../button_state_machine/include/Input/ButtonStateMachine/ButtonState.h"

class HoldState final : public ButtonState
{
public:
    explicit HoldState(ButtonStateMachine& button_state_machine_arg, uint64_t debounce_milliseconds_arg = 20U);

    void tick(uint64_t current_milliseconds) override;
    const char* get_name() const override;

private:
    uint64_t debounce_milliseconds;
};
