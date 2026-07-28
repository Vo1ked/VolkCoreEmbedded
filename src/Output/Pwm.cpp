#include "Output/Pwm.hpp"

Pwm::Pwm(
    const VolkCorePlatformApi& platformApi,
    const VolkCorePwmOutputConfiguration& configuration
)
    : _platform(platformApi),
      _configuration(configuration)
{
    if (
        _configuration.resolution_bits > 0 &&
        _configuration.resolution_bits < 32
    )
    {
        _maximumDuty =
            (UINT32_C(1) << _configuration.resolution_bits) - 1;
    }
}

Pwm::~Pwm()
{
    _platform.ClosePwmOutput(_pwmOutput);
    _pwmOutput = nullptr;
}

VolkCoreStatus Pwm::Initialize()
{
    if (_pwmOutput != nullptr)
    {
        return VOLK_CORE_STATUS_ALREADY_INITIALIZED;
    }

    if (_maximumDuty == 0)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    return _platform.OpenPwmOutput(
        _configuration,
        _pwmOutput
    );
}

VolkCoreStatus Pwm::SetDuty(uint32_t duty)
{
    if (_pwmOutput == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_INITIALIZED;
    }

    if (duty > _maximumDuty)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    return _platform.WritePwmOutput(_pwmOutput, duty);
}

uint32_t Pwm::GetMaximumDuty() const
{
    return _maximumDuty;
}

