#pragma once

#include <Input/ButtonStateMachine/ButtonConfig.h>

class LongPressButtonConfig final : public ButtonConfig
{
public:
    LongPressButtonConfig(ButtonSubscription subscription);

    ButtonStateGraph CreateStateGraph(
        ButtonStateMachine& buttonStateMachine
    ) const override;

    ButtonStateId GetStartStateId() const override;

    unsigned long debounceMilliseconds = 20;
    unsigned long longPressDuration = 2000;
};