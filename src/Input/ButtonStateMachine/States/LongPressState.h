#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class LongPressState final : public ButtonState
{
public:
    LongPressState(
        ButtonStateMachine& button_state_machine_arg,
        unsigned long duration_milliseconds_arg,
        unsigned long debounce_milliseconds_arg
    );

    void tick(unsigned long current_milliseconds) override;
    const char* get_name() const override;

private:
    unsigned long duration_milliseconds;
    unsigned long debounce_milliseconds;
};
