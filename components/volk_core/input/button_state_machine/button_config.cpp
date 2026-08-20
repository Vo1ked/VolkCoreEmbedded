#include "volk_core/input/button_config.h"

ButtonConfig::ButtonConfig(ButtonSubscription subscription_arg)
    : subscription(subscription_arg){ }

ButtonConfig::~ButtonConfig() = default;

ButtonSubscription ButtonConfig::get_subscription() const
{
    return subscription;
}
