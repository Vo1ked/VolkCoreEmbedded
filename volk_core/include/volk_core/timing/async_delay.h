#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "volk_core/subscriptions/subscriptions.h"
#include "volk_core/timing/time_counter.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT 200U
#define ASYNC_DELAY_SUBSCRIPTION_NAME_CAPACITY 64U

typedef subscription_callback_t async_delay_callback_t;
typedef void (*async_delay_log_callback_t)(void* context, const char* message);

typedef struct async_delay_config_t
{
    time_counter_t time_counter;
    void* log_context;
    async_delay_log_callback_t log_callback;
    size_t maximum_subscriptions_count;
    bool enable_logs;
} async_delay_config_t;

typedef struct async_delay_subscription_state_t
{
    subscription_id_t subscription_id;
    uint64_t delay_milliseconds;
    uint64_t start_time_milliseconds;
    subscription_t subscription;
    arg_subscription_t arg_subscription;
    bool is_repeat;
    char name[ASYNC_DELAY_SUBSCRIPTION_NAME_CAPACITY];
} async_delay_subscription_state_t;

typedef struct async_delay_t async_delay_t;

typedef struct async_delay_methods_t
{
    subscription_id_t (*once)(async_delay_t* async_delay, uint64_t delay_milliseconds, subscription_t subscription, const char* name);
    subscription_id_t (*once_with_arg)(async_delay_t* async_delay, uint64_t delay_milliseconds, arg_subscription_t arg_subscription, const char* name);
    subscription_id_t (*every)(async_delay_t* async_delay, uint64_t delay_milliseconds, subscription_t subscription, const char* name);
    subscription_id_t (*every_with_arg)(async_delay_t* async_delay, uint64_t delay_milliseconds, arg_subscription_t arg_subscription, const char* name);
    bool (*unsubscribe)(async_delay_t* async_delay, subscription_id_t subscription_id);
    void (*tick)(async_delay_t* async_delay);
    void (*clear)(async_delay_t* async_delay);
    
} async_delay_methods_t;

struct async_delay_t
{
    const async_delay_methods_t* methods;
    async_delay_config_t configuration;
    async_delay_subscription_state_t subscriptions[ASYNC_DELAY_MAXIMUM_SUBSCRIPTIONS_COUNT];
    size_t subscriptions_count;
    subscription_id_t last_subscription_id;
};

bool async_delay_init(async_delay_t* async_delay, const async_delay_config_t* configuration);
subscription_id_t async_delay_once(async_delay_t* async_delay, uint64_t delay_milliseconds, subscription_t subscription, const char* name);
subscription_id_t async_delay_once_with_arg(async_delay_t* async_delay, uint64_t delay_milliseconds, arg_subscription_t subscription, const char* name);
subscription_id_t async_delay_every(async_delay_t* async_delay, uint64_t delay_milliseconds, subscription_t subscription, const char* name);
subscription_id_t async_delay_every_with_arg(async_delay_t* async_delay, uint64_t delay_milliseconds, arg_subscription_t subscription, const char* name);
bool async_delay_unsubscribe(async_delay_t* async_delay, subscription_id_t subscription_id);
void async_delay_tick(async_delay_t* async_delay);
void async_delay_clear(async_delay_t* async_delay);

#ifdef __cplusplus
}
#endif
