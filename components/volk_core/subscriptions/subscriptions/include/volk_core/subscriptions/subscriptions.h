#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef uint32_t subscription_id_t;

typedef void (*subscription_callback_t)(void* context);
typedef void (*value_subscription_callback_t)(void* context, float value);
typedef void (*integer_subscription_callback_t)(void* context, int value);
typedef void (*message_subscription_callback_t)(void* context, const char* message);
typedef void (*arg_subscription_callback_t)(void* context, void* arg);

typedef struct subscription_t
{
    void* context;
    subscription_callback_t callback;
} subscription_t;

typedef struct arg_subscription_t
{
    void* context;
    void* arg;
    arg_subscription_callback_t callback;
} arg_subscription_t;

typedef struct value_subscription_t
{
    void* context;
    value_subscription_callback_t callback;
} value_subscription_t;

typedef struct integer_subscription_t
{
    void* context;
    integer_subscription_callback_t callback;
} integer_subscription_t;

typedef struct message_subscription_t
{
    void* context;
    message_subscription_callback_t callback;
} message_subscription_t;

#ifdef __cplusplus
}
#endif
