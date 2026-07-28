#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "volk_core/platform.h"
#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct VolkCoreAcceleratingChasePatternConfiguration
{
    const uint32_t* pins;
    size_t pins_count;
    uint64_t start_interval_milliseconds;
    uint64_t interval_step_milliseconds;
    uint64_t fine_step_threshold_milliseconds;
    uint32_t fine_step_divider;
    bool active_high;
} VolkCoreAcceleratingChasePatternConfiguration;

typedef struct VolkCoreAcceleratingChasePattern
    VolkCoreAcceleratingChasePattern;

VolkCoreStatus VolkCoreAcceleratingChasePattern_Create(
    const VolkCorePlatformApi* platform_api,
    const VolkCoreAcceleratingChasePatternConfiguration* configuration,
    VolkCoreAcceleratingChasePattern** output_pattern
);

void VolkCoreAcceleratingChasePattern_Destroy(
    VolkCoreAcceleratingChasePattern* pattern
);

VolkCoreStatus VolkCoreAcceleratingChasePattern_Start(
    VolkCoreAcceleratingChasePattern* pattern
);

void VolkCoreAcceleratingChasePattern_Stop(
    VolkCoreAcceleratingChasePattern* pattern
);

void VolkCoreAcceleratingChasePattern_Tick(
    VolkCoreAcceleratingChasePattern* pattern
);

#ifdef __cplusplus
}
#endif

