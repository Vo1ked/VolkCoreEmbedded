#pragma once

#include <stdint.h>

#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum VolkCoreLogLevel
{
    VOLK_CORE_LOG_LEVEL_ERROR = 0,
    VOLK_CORE_LOG_LEVEL_WARNING = 1,
    VOLK_CORE_LOG_LEVEL_INFO = 2,
    VOLK_CORE_LOG_LEVEL_DEBUG = 3
} VolkCoreLogLevel;

typedef enum VolkCoreDigitalPull
{
    VOLK_CORE_DIGITAL_PULL_NONE = 0,
    VOLK_CORE_DIGITAL_PULL_UP = 1,
    VOLK_CORE_DIGITAL_PULL_DOWN = 2
} VolkCoreDigitalPull;

typedef enum VolkCoreDigitalInterruptEdge
{
    VOLK_CORE_DIGITAL_INTERRUPT_DISABLED = 0,
    VOLK_CORE_DIGITAL_INTERRUPT_RISING = 1,
    VOLK_CORE_DIGITAL_INTERRUPT_FALLING = 2,
    VOLK_CORE_DIGITAL_INTERRUPT_CHANGE = 3
} VolkCoreDigitalInterruptEdge;

typedef enum VolkCoreAnalogAttenuation
{
    VOLK_CORE_ANALOG_ATTENUATION_0_DB = 0,
    VOLK_CORE_ANALOG_ATTENUATION_2_5_DB = 1,
    VOLK_CORE_ANALOG_ATTENUATION_6_DB = 2,
    VOLK_CORE_ANALOG_ATTENUATION_12_DB = 3
} VolkCoreAnalogAttenuation;

typedef struct VolkCoreAnalogInputConfiguration
{
    uint32_t pin;
    uint8_t bit_width;
    VolkCoreAnalogAttenuation attenuation;
} VolkCoreAnalogInputConfiguration;

typedef struct VolkCorePwmOutputConfiguration
{
    uint32_t pin;
    uint8_t channel;
    uint8_t timer;
    uint8_t resolution_bits;
    uint32_t frequency_hertz;
} VolkCorePwmOutputConfiguration;

typedef void (*VolkCoreDigitalInterruptCallback)(void* callback_context);

typedef struct VolkCorePlatformApi
{
    void* context;

    uint64_t (*get_milliseconds)(void* context);
    void (*write_log)(
        void* context,
        VolkCoreLogLevel level,
        const char* message
    );

    VolkCoreStatus (*configure_digital_output)(
        void* context,
        uint32_t pin
    );
    VolkCoreStatus (*write_digital_output)(
        void* context,
        uint32_t pin,
        int32_t level
    );
    VolkCoreStatus (*configure_digital_input)(
        void* context,
        uint32_t pin,
        VolkCoreDigitalPull pull
    );
    VolkCoreStatus (*read_digital_input)(
        void* context,
        uint32_t pin,
        int32_t* output_level
    );
    VolkCoreStatus (*register_digital_input_interrupt)(
        void* context,
        uint32_t pin,
        VolkCoreDigitalInterruptEdge edge,
        VolkCoreDigitalInterruptCallback callback,
        void* callback_context
    );
    VolkCoreStatus (*unregister_digital_input_interrupt)(
        void* context,
        uint32_t pin
    );

    VolkCoreStatus (*open_analog_input)(
        void* context,
        const VolkCoreAnalogInputConfiguration* configuration,
        void** output_analog_input
    );
    VolkCoreStatus (*read_analog_input)(
        void* context,
        void* analog_input,
        int32_t* output_raw_value
    );
    void (*close_analog_input)(
        void* context,
        void* analog_input
    );

    VolkCoreStatus (*open_pwm_output)(
        void* context,
        const VolkCorePwmOutputConfiguration* configuration,
        void** output_pwm
    );
    VolkCoreStatus (*write_pwm_output)(
        void* context,
        void* pwm_output,
        uint32_t duty
    );
    void (*close_pwm_output)(
        void* context,
        void* pwm_output
    );
} VolkCorePlatformApi;

#ifdef __cplusplus
}
#endif

