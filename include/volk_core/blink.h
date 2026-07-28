#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/async_delay.h"
#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum VolkCoreBlinkState
{
    VOLK_CORE_BLINK_DISABLED = 0,
    VOLK_CORE_BLINK_ENABLED = 1
} VolkCoreBlinkState;

typedef struct VolkCoreBlink VolkCoreBlink;

VolkCoreStatus VolkCoreBlink_Create(
    VolkCoreAsyncDelay* async_delay,
    uint32_t pin,
    bool active_high,
    VolkCoreBlink** output_blink
);

void VolkCoreBlink_Destroy(VolkCoreBlink* blink);

uint32_t VolkCoreBlink_Once(
    VolkCoreBlink* blink,
    uint64_t on_milliseconds
);

uint32_t VolkCoreBlink_Repeat(
    VolkCoreBlink* blink,
    uint32_t repeat_count,
    uint64_t on_milliseconds,
    uint64_t off_milliseconds
);

uint32_t VolkCoreBlink_Loop(
    VolkCoreBlink* blink,
    uint64_t on_milliseconds,
    uint64_t off_milliseconds
);

void VolkCoreBlink_Stop(VolkCoreBlink* blink);

VolkCoreStatus VolkCoreBlink_SetState(
    VolkCoreBlink* blink,
    VolkCoreBlinkState state
);

VolkCoreBlinkState VolkCoreBlink_GetState(
    const VolkCoreBlink* blink
);

#ifdef __cplusplus
}
#endif

