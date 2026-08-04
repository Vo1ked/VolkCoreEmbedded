#pragma once

#include <Timing/AsyncDelayC.h>

#ifdef __cplusplus

struct AsyncDelayOptions
{
public:
    void* log_context = nullptr;
    async_delay_log_callback_t log_callback = nullptr;
    size_t maximum_subscriptions_count =
        ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT;
    bool enable_logs = false;
};

class AsyncDelay
{
public:
    using Callback = async_delay_callback_t;
    using Subscription = async_delay_subscription_t;
    using SubscriptionId = async_delay_subscription_id_t;

    explicit AsyncDelay(
        TimeCounter& time_counter_arg,
        const AsyncDelayOptions& options = AsyncDelayOptions{});

    SubscriptionId once(
        uint64_t delay_milliseconds,
        Subscription subscription,
        const char* name = nullptr);

    template<typename SubscriptionType>
    SubscriptionId once(
        uint64_t delay_milliseconds,
        const SubscriptionType& subscription,
        const char* name = nullptr)
    {
        return once(
            delay_milliseconds,
            Subscription{subscription.context, subscription.callback},
            name);
    }

    SubscriptionId every(
        uint64_t delay_milliseconds,
        Subscription subscription,
        const char* name = nullptr);

    template<typename SubscriptionType>
    SubscriptionId every(
        uint64_t delay_milliseconds,
        const SubscriptionType& subscription,
        const char* name = nullptr)
    {
        return every(
            delay_milliseconds,
            Subscription{subscription.context, subscription.callback},
            name);
    }

    void unsubscribe(SubscriptionId subscription_id);
    void tick();
    void clear();

    async_delay_t* native_handle();
    const async_delay_t* native_handle() const;

private:
    static uint64_t get_time_milliseconds(void* context);

    TimeCounter& time_counter;
    async_delay_t native_instance{};
};

#endif
