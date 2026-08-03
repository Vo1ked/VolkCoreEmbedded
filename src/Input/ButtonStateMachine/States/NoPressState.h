#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class NoPressState final : public ButtonState
{
public:
    explicit NoPressState(ButtonStateMachine& button_state_machine_arg);

    void tick(unsigned long current_milliseconds) override;
    const char* get_name() const override;
};
