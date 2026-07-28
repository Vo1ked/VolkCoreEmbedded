#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/async_delay.h"
#include "volk_core/callbacks.h"
#include "volk_core/ease.h"
#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct VolkCoreValueAnimator VolkCoreValueAnimator;

VolkCoreStatus VolkCoreValueAnimator_Create(
    VolkCoreAsyncDelay* async_delay,
    VolkCoreValueAnimator** output_value_animator
);

void VolkCoreValueAnimator_Destroy(
    VolkCoreValueAnimator* value_animator
);

uint32_t VolkCoreValueAnimator_Animate(
    VolkCoreValueAnimator* value_animator,
    float start_value,
    float target_value,
    uint64_t duration_milliseconds,
    VolkCoreEaseType curve,
    VolkCoreValueSubscription on_change
);

void VolkCoreValueAnimator_Stop(
    VolkCoreValueAnimator* value_animator
);

bool VolkCoreValueAnimator_IsAnimating(
    const VolkCoreValueAnimator* value_animator
);

#ifdef __cplusplus
}
#endif

