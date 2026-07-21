#pragma once

#include <Input/ButtonStateMachine/ButtonStateTypes.h>
#include <Events/Events.h>

class ButtonStateGraph;
class ButtonStateMachine;


class ButtonConfig
{
public:
    ButtonConfig(ButtonSubscription subscription);

    virtual ~ButtonConfig();

    ButtonConfig(const ButtonConfig&) = delete;
    ButtonConfig& operator=(const ButtonConfig&) = delete;

    virtual ButtonStateGraph CreateStateGraph(
        ButtonStateMachine& buttonStateMachine
    ) const = 0;

    virtual ButtonStateId GetStartStateId() const = 0;

    ButtonSubscription GetSubscription() const { return _subscription;};

private:
    ButtonSubscription _subscription;
};
