#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class HoldState final : public ButtonState
{
public:
    explicit HoldState(
        ButtonStateMachine& button_state_machine_arg,
        unsigned long debounce_milliseconds_arg = 20
    );

    void tick(unsigned long current_milliseconds) override;
    const char* get_name() const override;

private:
    unsigned long debounce_milliseconds;
};
