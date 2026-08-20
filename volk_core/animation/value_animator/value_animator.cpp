#include "volk_core/animation/value_animator.h"

#include <string.h>

namespace
{
constexpr uint64_t default_update_interval_milliseconds = 16U;

uint64_t get_current_time_milliseconds(const value_animator_t* value_animator)
{
    const time_counter_t time_counter =
        value_animator->configuration.async_delay->configuration.time_counter;

    return time_counter.get_milliseconds(time_counter.context);
}

void notify_value(const value_animator_t* value_animator, float value)
{
    value_animator->on_change.callback(value_animator->on_change.context, value);
}

void on_animation_tick(void* context)
{
    value_animator_t* value_animator = static_cast<value_animator_t*>(context);

    if (value_animator == nullptr || !value_animator->is_animating)
    {
        return;
    }

    const uint64_t elapsed_milliseconds =
        get_current_time_milliseconds(value_animator) -
        value_animator->start_time_milliseconds;

    if (elapsed_milliseconds >= value_animator->duration_milliseconds)
    {
        async_delay_unsubscribe(
            value_animator->configuration.async_delay,
            value_animator->delay_subscription_id);
        value_animator->delay_subscription_id = 0U;
        value_animator->is_animating = false;
        notify_value(value_animator, value_animator->target_value);
        return;
    }

    ease_t ease = {};
    ease_init(&ease);

    const double normalized_time =
        static_cast<double>(elapsed_milliseconds) /
        static_cast<double>(value_animator->duration_milliseconds);
    const double eased_time =
        ease_get_value(&ease, normalized_time, value_animator->ease_type);
    const float current_value =
        value_animator->start_value +
        (value_animator->target_value - value_animator->start_value) *
            static_cast<float>(eased_time);

    notify_value(value_animator, current_value);
}

const value_animator_methods_t value_animator_methods = {
    value_animator_animate,
    value_animator_stop,
    value_animator_is_animating
};
}

extern "C" bool value_animator_init(value_animator_t* value_animator, const value_animator_config_t* configuration)
{
    if (
        value_animator == nullptr ||
        configuration == nullptr ||
        configuration->async_delay == nullptr ||
        configuration->async_delay->configuration.time_counter.get_milliseconds == nullptr)
    {
        return false;
    }

    memset(value_animator, 0, sizeof(*value_animator));
    value_animator->methods = &value_animator_methods;
    value_animator->configuration = *configuration;

    if (value_animator->configuration.update_interval_milliseconds == 0U)
    {
        value_animator->configuration.update_interval_milliseconds =
            default_update_interval_milliseconds;
    }

    value_animator->initialized = true;
    return true;
}

extern "C" subscription_id_t value_animator_animate(
    value_animator_t* value_animator,
    float start_value,
    float target_value,
    uint64_t duration_milliseconds,
    ease_type_t ease_type,
    value_subscription_t on_change)
{
    if (
        value_animator == nullptr ||
        !value_animator->initialized ||
        on_change.callback == nullptr)
    {
        return 0U;
    }

    value_animator_stop(value_animator);

    value_animator->on_change = on_change;
    value_animator->start_value = start_value;
    value_animator->target_value = target_value;
    value_animator->duration_milliseconds = duration_milliseconds;
    value_animator->ease_type = ease_type;

    if (duration_milliseconds == 0U || start_value == target_value)
    {
        notify_value(value_animator, target_value);
        return 0U;
    }

    value_animator->start_time_milliseconds =
        get_current_time_milliseconds(value_animator);

    const subscription_t subscription = {
        value_animator,
        on_animation_tick
    };
    value_animator->delay_subscription_id = async_delay_every(
        value_animator->configuration.async_delay,
        value_animator->configuration.update_interval_milliseconds,
        subscription,
        "Value Animator");

    if (value_animator->delay_subscription_id == 0U)
    {
        return 0U;
    }

    value_animator->is_animating = true;
    notify_value(value_animator, start_value);

    return value_animator->delay_subscription_id;
}

extern "C" bool value_animator_stop(value_animator_t* value_animator)
{
    if (value_animator == nullptr || !value_animator->initialized)
    {
        return false;
    }

    if (value_animator->delay_subscription_id == 0U)
    {
        value_animator->is_animating = false;
        return true;
    }

    const bool was_unsubscribed = async_delay_unsubscribe(
        value_animator->configuration.async_delay,
        value_animator->delay_subscription_id);
    value_animator->delay_subscription_id = 0U;
    value_animator->is_animating = false;
    return was_unsubscribed;
}

extern "C" bool value_animator_is_animating(const value_animator_t* value_animator)
{
    return value_animator != nullptr &&
        value_animator->initialized &&
        value_animator->is_animating;
}
