#pragma once

#include <stdint.h>

#include "../../../../button_state_machine/include/Input/ButtonStateMachine/ButtonConfig.h"

class LongPressButtonConfig final : public ButtonConfig
{
public:
    explicit LongPressButtonConfig(ButtonSubscription subscription_arg);

    ButtonStateGraph create_state_graph(ButtonStateMachine& button_state_machine) const override;

    ButtonStateId get_start_state_id() const override;

    uint64_t debounce_milliseconds = 20U;
    uint64_t long_press_duration = 2000U;
};
