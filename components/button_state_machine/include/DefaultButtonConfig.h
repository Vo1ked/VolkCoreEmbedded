#pragma once

#include <stdint.h>

#include "../../../../button_state_machine/include/Input/ButtonStateMachine/ButtonConfig.h"

class DefaultButtonConfig final : public ButtonConfig
{
public:
    explicit DefaultButtonConfig(ButtonSubscription subscription_arg);

    ButtonStateGraph create_state_graph(ButtonStateMachine& button_state_machine) const override;

    ButtonStateId get_start_state_id() const override;

    uint64_t debounce_milliseconds = 20U;
};
