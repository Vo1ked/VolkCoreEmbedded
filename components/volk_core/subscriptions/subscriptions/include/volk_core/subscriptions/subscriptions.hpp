#pragma once

#include "volk_core/subscriptions/subscriptions.h"

#ifdef __cplusplus

class ButtonStateMachine;

using Callback = subscription_callback_t;
using ValueCallback = value_subscription_callback_t;
using Subscription = subscription_t;
using ValueSubscription = value_subscription_t;

using ButtonEventCallback = void (*)(void* context, ButtonStateMachine& state_machine);

struct ButtonSubscription
{
public:
    void* context = nullptr;
    ButtonEventCallback callback = nullptr;
};

#endif
