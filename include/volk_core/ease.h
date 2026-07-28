#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum VolkCoreEaseType
{
    VOLK_CORE_EASE_LINEAR = 0,
    VOLK_CORE_EASE_SINE_IN = 1,
    VOLK_CORE_EASE_SINE_OUT = 2,
    VOLK_CORE_EASE_SINE_IN_OUT = 3,
    VOLK_CORE_EASE_QUADRATIC_IN = 4,
    VOLK_CORE_EASE_QUADRATIC_OUT = 5,
    VOLK_CORE_EASE_QUADRATIC_IN_OUT = 6,
    VOLK_CORE_EASE_CUBIC_IN = 7,
    VOLK_CORE_EASE_CUBIC_OUT = 8,
    VOLK_CORE_EASE_CUBIC_IN_OUT = 9
} VolkCoreEaseType;

double VolkCoreEase_Get(double input, VolkCoreEaseType curve);

#ifdef __cplusplus
}
#endif

