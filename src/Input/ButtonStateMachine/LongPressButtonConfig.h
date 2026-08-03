#pragma once

#include <Input/ButtonStateMachine/ButtonConfig.h>

class LongPressButtonConfig final : public ButtonConfig
{
public:
    LongPressButtonConfig(ButtonSubscription subscription_arg);

    ButtonStateGraph create_state_graph(
        ButtonStateMachine& button_state_machine
    ) const override;

    ButtonStateId get_start_state_id() const override;

    unsigned long debounce_milliseconds = 20;
    unsigned long long_press_duration = 2000;
};