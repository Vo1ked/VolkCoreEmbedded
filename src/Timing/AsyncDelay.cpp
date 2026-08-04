#include <Timing/AsyncDelay.h>

#include <stdio.h>
#include <string.h>

namespace
{
constexpr const char* default_subscription_name = "Subscription";

void send_log(async_delay_t* async_delay, const char* message)
{
    if (
        async_delay == nullptr ||
        !async_delay->configuration.enable_logs ||
        async_delay->configuration.log_callback == nullptr)
    {
        return;
    }

    async_delay->configuration.log_callback(
        async_delay->configuration.log_context,
        message);
}

size_t get_maximum_subscriptions_count(
    const async_delay_configuration_t& configuration)
{
    if (
        configuration.maximum_subscriptions_count == 0U ||
        configuration.maximum_subscriptions_count >
            ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT)
    {
        return ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT;
    }

    return configuration.maximum_subscriptions_count;
}

bool find_subscription_index(
    const async_delay_t* async_delay,
    async_delay_subscription_id_t subscription_id,
    size_t* subscription_index)
{
    if (async_delay == nullptr || subscription_index == nullptr)
    {
        return false;
    }

    for (size_t i = 0U; i < async_delay->subscriptions_count; i++)
    {
        if (async_delay->subscriptions[i].subscription_id == subscription_id)
        {
            *subscription_index = i;
            return true;
        }
    }

    return false;
}

async_delay_subscription_id_t create_subscription_id(
    async_delay_t* async_delay)
{
    do
    {
        async_delay->last_subscription_id++;

        if (async_delay->last_subscription_id == 0U)
        {
            async_delay->last_subscription_id++;
        }

        size_t subscription_index = 0U;
        if (!find_subscription_index(
                async_delay,
                async_delay->last_subscription_id,
                &subscription_index))
        {
            return async_delay->last_subscription_id;
        }
    }
    while (true);
}

void remove_at(async_delay_t* async_delay, size_t subscription_index)
{
    if (
        async_delay == nullptr ||
        subscription_index >= async_delay->subscriptions_count)
    {
        return;
    }

    for (
        size_t i = subscription_index;
        i + 1U < async_delay->subscriptions_count;
        i++)
    {
        async_delay->subscriptions[i] = async_delay->subscriptions[i + 1U];
    }

    async_delay->subscriptions_count--;
}

async_delay_subscription_id_t subscribe(
    async_delay_t* async_delay,
    uint64_t delay_milliseconds,
    async_delay_subscription_t subscription,
    bool is_repeat,
    const char* name)
{
    if (
        async_delay == nullptr ||
        async_delay->configuration.time_counter.get_time_milliseconds == nullptr ||
        subscription.callback == nullptr)
    {
        return 0U;
    }

    const size_t maximum_subscriptions_count =
        get_maximum_subscriptions_count(async_delay->configuration);

    if (async_delay->subscriptions_count >= maximum_subscriptions_count)
    {
        send_log(async_delay, "Subscription limit reached");
        return 0U;
    }

    async_delay_subscription_state_t& subscription_state =
        async_delay->subscriptions[async_delay->subscriptions_count];

    subscription_state.subscription_id = create_subscription_id(async_delay);
    subscription_state.delay_milliseconds = delay_milliseconds;
    subscription_state.start_time_milliseconds =
        async_delay->configuration.time_counter.get_time_milliseconds(
            async_delay->configuration.time_counter.context);
    subscription_state.subscription = subscription;
    subscription_state.is_repeat = is_repeat;

    if (name == nullptr || name[0] == '\0')
    {
        snprintf(
            subscription_state.name,
            sizeof(subscription_state.name),
            "%s #%lu",
            default_subscription_name,
            static_cast<unsigned long>(subscription_state.subscription_id));
    }
    else
    {
        snprintf(
            subscription_state.name,
            sizeof(subscription_state.name),
            "%s",
            name);
    }

    async_delay->subscriptions_count++;

    char message[128];
    snprintf(
        message,
        sizeof(message),
        "Subscription %s created with ID %lu",
        subscription_state.name,
        static_cast<unsigned long>(subscription_state.subscription_id));
    send_log(async_delay, message);

    return subscription_state.subscription_id;
}

const async_delay_methods_t async_delay_methods = {
    async_delay_once,
    async_delay_every,
    async_delay_unsubscribe,
    async_delay_tick,
    async_delay_clear
};
}

extern "C" bool async_delay_init(
    async_delay_t* async_delay,
    const async_delay_configuration_t* configuration)
{
    if (async_delay == nullptr || configuration == nullptr)
    {
        return false;
    }

    memset(async_delay, 0, sizeof(*async_delay));
    async_delay->methods = &async_delay_methods;
    async_delay->configuration = *configuration;
    async_delay->configuration.maximum_subscriptions_count =
        get_maximum_subscriptions_count(*configuration);

    return configuration->time_counter.get_time_milliseconds != nullptr;
}

extern "C" async_delay_subscription_id_t async_delay_once(
    async_delay_t* async_delay,
    uint64_t delay_milliseconds,
    async_delay_subscription_t subscription,
    const char* name)
{
    return subscribe(
        async_delay,
        delay_milliseconds,
        subscription,
        false,
        name);
}

extern "C" async_delay_subscription_id_t async_delay_every(
    async_delay_t* async_delay,
    uint64_t delay_milliseconds,
    async_delay_subscription_t subscription,
    const char* name)
{
    return subscribe(
        async_delay,
        delay_milliseconds,
        subscription,
        true,
        name);
}

extern "C" bool async_delay_unsubscribe(
    async_delay_t* async_delay,
    async_delay_subscription_id_t subscription_id)
{
    size_t subscription_index = 0U;
    if (!find_subscription_index(
            async_delay,
            subscription_id,
            &subscription_index))
    {
        return false;
    }

    char message[96];
    snprintf(
        message,
        sizeof(message),
        "Subscription %s removed",
        async_delay->subscriptions[subscription_index].name);
    send_log(async_delay, message);

    remove_at(async_delay, subscription_index);
    return true;
}

extern "C" void async_delay_tick(async_delay_t* async_delay)
{
    if (
        async_delay == nullptr ||
        async_delay->configuration.time_counter.get_time_milliseconds == nullptr)
    {
        return;
    }

    const uint64_t current_time_milliseconds =
        async_delay->configuration.time_counter.get_time_milliseconds(
            async_delay->configuration.time_counter.context);

    async_delay_subscription_id_t ready_subscription_ids[
        ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT];
    size_t ready_subscriptions_count = 0U;

    // Зберігаємо ідентифікатори, бо callback може змінити масив підписок.
    for (size_t i = 0U; i < async_delay->subscriptions_count; i++)
    {
        const async_delay_subscription_state_t& subscription =
            async_delay->subscriptions[i];

        if (
            current_time_milliseconds - subscription.start_time_milliseconds >=
            subscription.delay_milliseconds)
        {
            ready_subscription_ids[ready_subscriptions_count] =
                subscription.subscription_id;
            ready_subscriptions_count++;
        }
    }

    for (size_t i = 0U; i < ready_subscriptions_count; i++)
    {
        size_t subscription_index = 0U;
        if (!find_subscription_index(
                async_delay,
                ready_subscription_ids[i],
                &subscription_index))
        {
            continue;
        }

        async_delay_subscription_state_t& subscription_state =
            async_delay->subscriptions[subscription_index];

        const async_delay_subscription_t subscription =
            subscription_state.subscription;

        if (subscription_state.is_repeat)
        {
            // Оновлюємо час до callback, бо він може видалити підписку.
            subscription_state.start_time_milliseconds =
                current_time_milliseconds;
        }
        else
        {
            remove_at(async_delay, subscription_index);
        }

        subscription.callback(subscription.context);
    }
}

extern "C" void async_delay_clear(async_delay_t* async_delay)
{
    if (async_delay == nullptr)
    {
        return;
    }

    async_delay->subscriptions_count = 0U;
}

AsyncDelay::AsyncDelay(
    TimeCounter& time_counter_arg,
    const AsyncDelayOptions& options)
    : time_counter(time_counter_arg)
{
    const async_delay_configuration_t configuration = {
        time_counter_t{this, get_time_milliseconds},
        options.log_context,
        options.log_callback,
        options.maximum_subscriptions_count,
        options.enable_logs
    };

    async_delay_init(&native_instance, &configuration);
}

AsyncDelay::SubscriptionId AsyncDelay::once(
    uint64_t delay_milliseconds,
    Subscription subscription,
    const char* name)
{
    return async_delay_once(
        &native_instance,
        delay_milliseconds,
        subscription,
        name);
}

AsyncDelay::SubscriptionId AsyncDelay::every(
    uint64_t delay_milliseconds,
    Subscription subscription,
    const char* name)
{
    return async_delay_every(
        &native_instance,
        delay_milliseconds,
        subscription,
        name);
}

void AsyncDelay::unsubscribe(SubscriptionId subscription_id)
{
    async_delay_unsubscribe(&native_instance, subscription_id);
}

void AsyncDelay::tick()
{
    async_delay_tick(&native_instance);
}

void AsyncDelay::clear()
{
    async_delay_clear(&native_instance);
}

async_delay_t* AsyncDelay::native_handle()
{
    return &native_instance;
}

const async_delay_t* AsyncDelay::native_handle() const
{
    return &native_instance;
}

uint64_t AsyncDelay::get_time_milliseconds(void* context)
{
    AsyncDelay* async_delay = static_cast<AsyncDelay*>(context);
    return async_delay->time_counter.get_time_milliseconds();
}
