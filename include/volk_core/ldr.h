#pragma once

#include <stdint.h>

#include "volk_core/async_delay.h"
#include "volk_core/callbacks.h"
#include "volk_core/platform.h"
#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct VolkCoreLdrConfiguration
{
    VolkCoreAnalogInputConfiguration analog_input;
    uint64_t check_interval_milliseconds;
} VolkCoreLdrConfiguration;

typedef struct VolkCoreLdr VolkCoreLdr;

VolkCoreStatus VolkCoreLdr_Create(
    VolkCoreAsyncDelay* async_delay,
    const VolkCoreLdrConfiguration* configuration,
    VolkCoreLdr** output_ldr
);

void VolkCoreLdr_Destroy(VolkCoreLdr* ldr);

VolkCoreStatus VolkCoreLdr_Start(
    VolkCoreLdr* ldr,
    VolkCoreValueSubscription on_value_changed
);

void VolkCoreLdr_Stop(VolkCoreLdr* ldr);

VolkCoreStatus VolkCoreLdr_Read(
    VolkCoreLdr* ldr,
    int32_t* output_raw_value
);

#ifdef __cplusplus
}
#endif

