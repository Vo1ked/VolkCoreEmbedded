#include <Input/ButtonStateMachine/ButtonConfig.h>

ButtonConfig::ButtonConfig(ButtonSubscription subscription_arg)
    : subscription(subscription_arg)
{
}

ButtonConfig::~ButtonConfig() = default;

ButtonSubscription ButtonConfig::get_subscription() const
{
    return subscription;
}
