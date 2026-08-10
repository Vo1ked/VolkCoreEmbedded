#pragma once

#include <stdint.h>

#include "../../../../../button_state_machine/include/Input/ButtonStateMachine/ButtonState.h"

class LongPressState final : public ButtonState
{
public:
    LongPressState(ButtonStateMachine& button_state_machine_arg, uint64_t duration_milliseconds_arg, uint64_t debounce_milliseconds_arg);

    void tick(uint64_t current_milliseconds) override;
    const char* get_name() const override;

private:
    uint64_t duration_milliseconds;
    uint64_t debounce_milliseconds;
};
