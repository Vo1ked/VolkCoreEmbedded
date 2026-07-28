#pragma once

#include <stdint.h>

#include "volk_core/platform.h"
#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct VolkCorePwm VolkCorePwm;

VolkCoreStatus VolkCorePwm_Create(
    const VolkCorePlatformApi* platform_api,
    const VolkCorePwmOutputConfiguration* configuration,
    VolkCorePwm** output_pwm
);

void VolkCorePwm_Destroy(VolkCorePwm* pwm);

VolkCoreStatus VolkCorePwm_SetDuty(
    VolkCorePwm* pwm,
    uint32_t duty
);

uint32_t VolkCorePwm_GetMaximumDuty(const VolkCorePwm* pwm);

#ifdef __cplusplus
}
#endif

