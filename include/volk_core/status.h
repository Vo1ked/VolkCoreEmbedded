#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum VolkCoreStatus
{
    VOLK_CORE_STATUS_OK = 0,
    VOLK_CORE_STATUS_INVALID_ARGUMENT = 1,
    VOLK_CORE_STATUS_NOT_INITIALIZED = 2,
    VOLK_CORE_STATUS_ALREADY_INITIALIZED = 3,
    VOLK_CORE_STATUS_CAPACITY_REACHED = 4,
    VOLK_CORE_STATUS_NOT_FOUND = 5,
    VOLK_CORE_STATUS_NOT_SUPPORTED = 6,
    VOLK_CORE_STATUS_PLATFORM_ERROR = 7,
    VOLK_CORE_STATUS_OUT_OF_MEMORY = 8
} VolkCoreStatus;

const char* VolkCoreStatus_ToString(VolkCoreStatus status);

#ifdef __cplusplus
}
#endif

