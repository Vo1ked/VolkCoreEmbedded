#pragma once

#include <cstdint>

#include "volk_core/platform.h"

class Platform final
{
public:
    explicit Platform(const VolkCorePlatformApi& platformApi);

    bool IsValid() const;
    uint64_t GetMilliseconds() const;
    void WriteLog(VolkCoreLogLevel level, const char* message) const;

    VolkCoreStatus ConfigureDigitalOutput(uint32_t pin) const;
    VolkCoreStatus WriteDigitalOutput(uint32_t pin, int32_t level) const;
    VolkCoreStatus ConfigureDigitalInput(
        uint32_t pin,
        VolkCoreDigitalPull pull
    ) const;
    VolkCoreStatus ReadDigitalInput(
        uint32_t pin,
        int32_t& outputLevel
    ) const;
    VolkCoreStatus RegisterDigitalInputInterrupt(
        uint32_t pin,
        VolkCoreDigitalInterruptEdge edge,
        VolkCoreDigitalInterruptCallback callback,
        void* callbackContext
    ) const;
    VolkCoreStatus UnregisterDigitalInputInterrupt(uint32_t pin) const;

    VolkCoreStatus OpenAnalogInput(
        const VolkCoreAnalogInputConfiguration& configuration,
        void*& outputAnalogInput
    ) const;
    VolkCoreStatus ReadAnalogInput(
        void* analogInput,
        int32_t& outputRawValue
    ) const;
    void CloseAnalogInput(void* analogInput) const;

    VolkCoreStatus OpenPwmOutput(
        const VolkCorePwmOutputConfiguration& configuration,
        void*& outputPwm
    ) const;
    VolkCoreStatus WritePwmOutput(
        void* pwmOutput,
        uint32_t duty
    ) const;
    void ClosePwmOutput(void* pwmOutput) const;

private:
    VolkCorePlatformApi _platformApi;
};

