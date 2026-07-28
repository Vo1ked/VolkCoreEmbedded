#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/callbacks.h"
#include "volk_core/platform.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct VolkCoreAsyncDelay VolkCoreAsyncDelay;

VolkCoreStatus VolkCoreAsyncDelay_Create(
    const VolkCorePlatformApi* platform_api,
    bool enable_logs,
    VolkCoreAsyncDelay** output_async_delay
);

void VolkCoreAsyncDelay_Destroy(VolkCoreAsyncDelay* async_delay);

uint32_t VolkCoreAsyncDelay_ScheduleOnce(
    VolkCoreAsyncDelay* async_delay,
    uint64_t delay_milliseconds,
    VolkCoreSubscription subscription,
    const char* name
);

uint32_t VolkCoreAsyncDelay_ScheduleEvery(
    VolkCoreAsyncDelay* async_delay,
    uint64_t interval_milliseconds,
    VolkCoreSubscription subscription,
    const char* name
);

bool VolkCoreAsyncDelay_Unsubscribe(
    VolkCoreAsyncDelay* async_delay,
    uint32_t subscription_id
);

void VolkCoreAsyncDelay_Tick(VolkCoreAsyncDelay* async_delay);

uint64_t VolkCoreAsyncDelay_GetMilliseconds(
    const VolkCoreAsyncDelay* async_delay
);

#ifdef __cplusplus
}
#endif

