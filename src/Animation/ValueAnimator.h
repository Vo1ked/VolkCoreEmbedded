#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <Math/Ease.h>
#include <Timing/AsyncDelay.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef void (*value_animator_callback_t)(void* context, float value);

typedef struct value_subscription_t
{
    void* context;
    value_animator_callback_t callback;
} value_subscription_t;

typedef struct value_animator_config_t
{
    async_delay_t* async_delay;
    uint64_t update_interval_milliseconds;
} value_animator_config_t;

typedef struct value_animator_t value_animator_t;

typedef struct value_animator_methods_t
{
    subscription_id_t (*animate)(
        value_animator_t* value_animator,
        float start_value,
        float target_value,
        uint64_t duration_milliseconds,
        ease_type_t ease_type,
        value_subscription_t on_change);

    bool (*stop)(value_animator_t* value_animator);
    bool (*is_animating)(const value_animator_t* value_animator);
} value_animator_methods_t;

struct value_animator_t
{
    const value_animator_methods_t* methods;
    value_animator_config_t configuration;
    value_subscription_t on_change;
    float start_value;
    float target_value;
    uint64_t duration_milliseconds;
    uint64_t start_time_milliseconds;
    subscription_id_t delay_subscription_id;
    ease_type_t ease_type;
    bool is_animating;
    bool initialized;
};

bool value_animator_init(
    value_animator_t* value_animator,
    const value_animator_config_t* configuration);

subscription_id_t value_animator_animate(
    value_animator_t* value_animator,
    float start_value,
    float target_value,
    uint64_t duration_milliseconds,
    ease_type_t ease_type,
    value_subscription_t on_change);

bool value_animator_stop(value_animator_t* value_animator);
bool value_animator_is_animating(const value_animator_t* value_animator);

#ifdef __cplusplus
}
#endif
