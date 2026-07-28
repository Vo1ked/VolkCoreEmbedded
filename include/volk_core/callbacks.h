#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef void (*VolkCoreCallback)(void* context);
typedef void (*VolkCoreValueCallback)(void* context, float value);
typedef void (*VolkCoreIntegerCallback)(void* context, int32_t value);

typedef struct VolkCoreSubscription
{
    void* context;
    VolkCoreCallback callback;
} VolkCoreSubscription;

typedef struct VolkCoreValueSubscription
{
    void* context;
    VolkCoreValueCallback callback;
} VolkCoreValueSubscription;

typedef struct VolkCoreIntegerSubscription
{
    void* context;
    VolkCoreIntegerCallback callback;
} VolkCoreIntegerSubscription;

#ifdef __cplusplus
}
#endif

