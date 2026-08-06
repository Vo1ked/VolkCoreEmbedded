#pragma once

#include <Input/ButtonStateMachine/ButtonStateTypes.h>
#include <Subscriptions/Subscriptions.hpp>

class ButtonStateGraph;
class ButtonStateMachine;


class ButtonConfig
{
public:
    ButtonConfig(ButtonSubscription subscription_arg);

    virtual ~ButtonConfig();

    ButtonConfig(const ButtonConfig&) = delete;
    ButtonConfig& operator=(const ButtonConfig&) = delete;

    virtual ButtonStateGraph create_state_graph(
        ButtonStateMachine& button_state_machine
    ) const = 0;

    virtual ButtonStateId get_start_state_id() const = 0;

    ButtonSubscription get_subscription() const { return subscription;};

private:
    ButtonSubscription subscription;
};
