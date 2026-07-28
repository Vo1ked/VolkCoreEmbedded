#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/async_delay.h"
#include "volk_core/callbacks.h"
#include "volk_core/platform.h"
#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct VolkCoreCalibrationConfiguration
{
    VolkCoreAnalogInputConfiguration analog_input;
    uint32_t measurements_count;
    uint64_t read_interval_milliseconds;
    bool enable_logs;
} VolkCoreCalibrationConfiguration;

typedef struct VolkCoreCalibration VolkCoreCalibration;

VolkCoreStatus VolkCoreCalibration_Create(
    VolkCoreAsyncDelay* async_delay,
    const VolkCoreCalibrationConfiguration* configuration,
    VolkCoreCalibration** output_calibration
);

void VolkCoreCalibration_Destroy(
    VolkCoreCalibration* calibration
);

VolkCoreStatus VolkCoreCalibration_Start(
    VolkCoreCalibration* calibration,
    VolkCoreIntegerSubscription on_completed
);

void VolkCoreCalibration_Stop(
    VolkCoreCalibration* calibration
);

bool VolkCoreCalibration_IsRunning(
    const VolkCoreCalibration* calibration
);

#ifdef __cplusplus
}
#endif

