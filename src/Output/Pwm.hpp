#pragma once

#include <cstdint>

#include "Platform/Platform.hpp"
#include "volk_core/platform.h"
#include "volk_core/status.h"

class Pwm final
{
public:
    Pwm(
        const VolkCorePlatformApi& platformApi,
        const VolkCorePwmOutputConfiguration& configuration
    );
    ~Pwm();

    Pwm(const Pwm&) = delete;
    Pwm& operator=(const Pwm&) = delete;

    VolkCoreStatus Initialize();
    VolkCoreStatus SetDuty(uint32_t duty);
    uint32_t GetMaximumDuty() const;

private:
    Platform _platform;
    VolkCorePwmOutputConfiguration _configuration;
    void* _pwmOutput = nullptr;
    uint32_t _maximumDuty = 0;
};

