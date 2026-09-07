#include "volk_core/timing/async_delay.h"
#include "volk_core/timing/async_delay.hpp"

#include <stdio.h>
#include <string.h>

namespace
{
constexpr const char* default_log_tag = "async_delay";
constexpr const char* default_subscription_name = "Subscription";

void send_log(async_delay_t* async_delay, log_message_type_t message_type, const char* message)
{
    if (async_delay == nullptr || !async_delay->configuration.enable_logs || async_delay->configuration.logger == nullptr)
    {
        return;
    }

    switch (message_type)
    {
        case LOG_MESSAGE_TYPE_LOG:
            logger_log(async_delay->configuration.logger, default_log_tag, message);
            break;
        case LOG_MESSAGE_TYPE_WARNING:
            logger_warning(async_delay->configuration.logger, default_log_tag, message);
            break;
        case LOG_MESSAGE_TYPE_ERROR:
            logger_error(async_delay->configuration.logger, default_log_tag, message);
            break;
        default:
            break;
    }
}

size_t get_maximum_subscriptions_count(const async_delay_config_t& configuration)
{
    if (configuration.maximum_subscriptions_count == 0U ||
        configuration.maximum_subscriptions_count > ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT)
    {
        return ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT;
    }

    return configuration.maximum_subscriptions_count;
}

bool find_subscription_index(const async_delay_t* async_delay, subscription_id_t subscription_id, size_t* subscription_index)
{
    if (async_delay == nullptr)
    {
        return false;
    }

    for (size_t i = 0U; i < async_delay->subscriptions_count; i++)
    {
        if (async_delay->subscriptions[i].subscription_id == subscription_id)
        {
            if (subscription_index != nullptr)
            {
                *subscription_index = i;
            }

            return true;
        }
    }

    return false;
}

subscription_id_t create_subscription_id(async_delay_t* async_delay)
{
    async_delay->last_subscription_id++;

    if (!find_subscription_index(async_delay, async_delay->last_subscription_id, nullptr))
    {
        return async_delay->last_subscription_id;
    }

    return create_subscription_id(async_delay);
}

void remove_at(async_delay_t* async_delay, size_t subscription_index)
{
    if (async_delay == nullptr || subscription_index >= async_delay->subscriptions_count)
    {
        return;
    }

    for (size_t i = subscription_index; i + 1U < async_delay->subscriptions_count; i++)
    {
        async_delay->subscriptions[i] = async_delay->subscriptions[i + 1U];
    }

    async_delay->subscriptions_count--;
}

subscription_id_t subscribe(async_delay_t* async_delay, uint64_t delay_milliseconds, subscription_t subscription,
                            arg_subscription_t arg_subscription, bool is_repeat, const char* name)
{
    if (async_delay == nullptr || async_delay->configuration.time_counter.get_milliseconds == nullptr ||
        (subscription.callback == nullptr && arg_subscription.callback == nullptr))
    {
        if (async_delay != nullptr)
        {
            send_log(async_delay, LOG_MESSAGE_TYPE_ERROR, "Failed to create subscription: invalid arguments");
        }

        return 0U;
    }

    const size_t maximum_subscriptions_count = get_maximum_subscriptions_count(async_delay->configuration);

    if (async_delay->subscriptions_count >= maximum_subscriptions_count)
    {
        send_log(async_delay, LOG_MESSAGE_TYPE_WARNING, "Subscription limit reached");
        return 0U;
    }

    async_delay_subscription_state_t& subscription_state = async_delay->subscriptions[async_delay->subscriptions_count];

    subscription_state.subscription_id = create_subscription_id(async_delay);
    subscription_state.delay_milliseconds = delay_milliseconds;
    subscription_state.start_time_milliseconds = async_delay->configuration.time_counter.get_milliseconds(
        async_delay->configuration.time_counter.context);
    subscription_state.subscription = subscription;
    subscription_state.arg_subscription = arg_subscription;
    subscription_state.is_repeat = is_repeat;

    if (name == nullptr || name[0] == '\0')
    {
        snprintf(subscription_state.name, sizeof(subscription_state.name), "%s #%lu", default_subscription_name,
                 static_cast<unsigned long>(subscription_state.subscription_id));
    }
    else
    {
        snprintf(subscription_state.name, sizeof(subscription_state.name), "%s", name);
    }

    async_delay->subscriptions_count++;

    char message[128];
    snprintf(message, sizeof(message), "Subscription %s created with ID %lu", subscription_state.name,
             static_cast<unsigned long>(subscription_state.subscription_id));
    send_log(async_delay, LOG_MESSAGE_TYPE_LOG, message);

    return subscription_state.subscription_id;
}

const async_delay_methods_t async_delay_methods = {
    async_delay_once,
    async_delay_once_with_arg,
    async_delay_every,
    async_delay_every_with_arg,
    async_delay_unsubscribe,
    async_delay_tick,
    async_delay_clear
};
}

extern "C" bool async_delay_init(async_delay_t* async_delay, const async_delay_config_t* configuration)
{
    if (async_delay == nullptr || configuration == nullptr)
    {
        return false;
    }

    memset(async_delay, 0, sizeof(*async_delay));
    async_delay->methods = &async_delay_methods;
    async_delay->configuration = *configuration;
    async_delay->configuration.maximum_subscriptions_count = get_maximum_subscriptions_count(*configuration);

    if (configuration->time_counter.get_milliseconds == nullptr)
    {
        send_log(async_delay, LOG_MESSAGE_TYPE_ERROR, "Initialization failed: time counter is not configured");
        return false;
    }

    send_log(async_delay, LOG_MESSAGE_TYPE_LOG, "Initialized");
    return true;
}

extern "C" subscription_id_t async_delay_once(async_delay_t* async_delay, uint64_t delay_milliseconds,
                                                subscription_t subscription, const char* name)
{
    return subscribe(async_delay, delay_milliseconds, subscription, {}, false, name);
}

extern "C" subscription_id_t async_delay_once_with_arg(async_delay_t* async_delay, uint64_t delay_milliseconds,
                                                         arg_subscription_t subscription, const char* name)
{
    return subscribe(async_delay, delay_milliseconds, {}, subscription, false, name);
}

extern "C" subscription_id_t async_delay_every(async_delay_t* async_delay, uint64_t delay_milliseconds,
                                                 subscription_t subscription, const char* name)
{
    return subscribe(async_delay, delay_milliseconds, subscription, {}, true, name);
}

extern "C" subscription_id_t async_delay_every_with_arg(async_delay_t* async_delay, uint64_t delay_milliseconds,
                                                          arg_subscription_t subscription, const char* name)
{
    return subscribe(async_delay, delay_milliseconds, {}, subscription, true, name);
}

extern "C" bool async_delay_unsubscribe(async_delay_t* async_delay, subscription_id_t subscription_id)
{
    size_t subscription_index = 0U;
    if (!find_subscription_index(async_delay, subscription_id, &subscription_index))
    {
        if (async_delay != nullptr)
        {
            send_log(async_delay, LOG_MESSAGE_TYPE_WARNING, "Subscription was not found");
        }

        return false;
    }

    char message[96];
    snprintf(message, sizeof(message), "Subscription %s removed", async_delay->subscriptions[subscription_index].name);
    send_log(async_delay, LOG_MESSAGE_TYPE_LOG, message);

    remove_at(async_delay, subscription_index);
    return true;
}

extern "C" void async_delay_tick(async_delay_t* async_delay)
{
    if (async_delay == nullptr || async_delay->configuration.time_counter.get_milliseconds == nullptr)
    {
        return;
    }

    const uint64_t current_time_milliseconds = async_delay->configuration.time_counter.get_milliseconds(
        async_delay->configuration.time_counter.context);

    subscription_id_t ready_subscription_ids[ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT];
    size_t ready_subscriptions_count = 0U;

    for (size_t i = 0U; i < async_delay->subscriptions_count; i++)
    {
        const async_delay_subscription_state_t& subscription = async_delay->subscriptions[i];

        if (current_time_milliseconds - subscription.start_time_milliseconds >= subscription.delay_milliseconds)
        {
            ready_subscription_ids[ready_subscriptions_count] = subscription.subscription_id;
            ready_subscriptions_count++;
        }
    }

    size_t subscription_index = 0U;
    for (size_t i = 0U; i < ready_subscriptions_count; i++)
    {
        if (!find_subscription_index(async_delay, ready_subscription_ids[i], &subscription_index))
        {
            continue;
        }

        const async_delay_subscription_state_t subscription_state = async_delay->subscriptions[subscription_index];

        if (subscription_state.is_repeat)
        {
            async_delay->subscriptions[subscription_index].start_time_milliseconds = current_time_milliseconds;
        }
        else
        {
            remove_at(async_delay, subscription_index);
        }

        if (subscription_state.subscription.callback != nullptr)
        {
            subscription_state.subscription.callback(subscription_state.subscription.context);
        }
        else if (subscription_state.arg_subscription.callback != nullptr)
        {
            subscription_state.arg_subscription.callback(subscription_state.arg_subscription.context,
                                                           subscription_state.arg_subscription.arg);
        }
    }
}

extern "C" void async_delay_clear(async_delay_t* async_delay)
{
    if (async_delay == nullptr)
    {
        return;
    }

    const bool had_subscriptions = async_delay->subscriptions_count > 0U;
    async_delay->subscriptions_count = 0U;

    if (had_subscriptions)
    {
        send_log(async_delay, LOG_MESSAGE_TYPE_LOG, "All subscriptions cleared");
    }
}

AsyncDelay::AsyncDelay(time_counter& time_counter_arg, const AsyncDelayOptions& options)
    : counter(time_counter_arg)
{
    const async_delay_config_t configuration = {
        time_counter_t{this, get_time_milliseconds},
        options.logger,
        options.maximum_subscriptions_count,
        options.enable_logs
    };

    async_delay_init(&instance, &configuration);
}

AsyncDelay::SubscriptionId AsyncDelay::once(uint64_t delay_milliseconds, Subscription subscription, const char* name)
{
    return async_delay_once(&instance, delay_milliseconds, subscription, name);
}

AsyncDelay::SubscriptionId AsyncDelay::every(uint64_t delay_milliseconds, Subscription subscription, const char* name)
{
    return async_delay_every(&instance, delay_milliseconds, subscription, name);
}

void AsyncDelay::unsubscribe(SubscriptionId subscription_id)
{
    async_delay_unsubscribe(&instance, subscription_id);
}

void AsyncDelay::tick()
{
    async_delay_tick(&instance);
}

void AsyncDelay::clear()
{
    async_delay_clear(&instance);
}

async_delay_t* AsyncDelay::native_handle()
{
    return &instance;
}

const async_delay_t* AsyncDelay::native_handle() const
{
    return &instance;
}

uint64_t AsyncDelay::get_time_milliseconds(void* context)
{
    AsyncDelay* async_delay = static_cast<AsyncDelay*>(context);
    return async_delay->counter.get_time_milliseconds();
}
