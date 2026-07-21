#pragma once

#include <Input/ButtonStateMachine/ButtonConfig.h>

class DefaultButtonConfig final : public ButtonConfig
{
public:
    DefaultButtonConfig(
        void* context,
        ButtonStateChangedCallback callback
    );

    ButtonStateGraph CreateStateGraph(
        ButtonStateMachine& buttonStateMachine
    ) const override;

    ButtonStateId GetStartStateId() const override;

    unsigned long debounceMilliseconds = 20;
};
