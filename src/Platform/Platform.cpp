#include "Platform/Platform.hpp"

Platform::Platform(const VolkCorePlatformApi& platformApi)
    : _platformApi(platformApi)
{
}

bool Platform::IsValid() const
{
    return _platformApi.get_milliseconds != nullptr;
}

uint64_t Platform::GetMilliseconds() const
{
    if (_platformApi.get_milliseconds == nullptr)
    {
        return 0;
    }

    return _platformApi.get_milliseconds(_platformApi.context);
}

void Platform::WriteLog(
    VolkCoreLogLevel level,
    const char* message
) const
{
    if (_platformApi.write_log == nullptr || message == nullptr)
    {
        return;
    }

    _platformApi.write_log(_platformApi.context, level, message);
}

VolkCoreStatus Platform::ConfigureDigitalOutput(uint32_t pin) const
{
    if (_platformApi.configure_digital_output == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.configure_digital_output(
        _platformApi.context,
        pin
    );
}

VolkCoreStatus Platform::WriteDigitalOutput(
    uint32_t pin,
    int32_t level
) const
{
    if (_platformApi.write_digital_output == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.write_digital_output(
        _platformApi.context,
        pin,
        level
    );
}

VolkCoreStatus Platform::ConfigureDigitalInput(
    uint32_t pin,
    VolkCoreDigitalPull pull
) const
{
    if (_platformApi.configure_digital_input == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.configure_digital_input(
        _platformApi.context,
        pin,
        pull
    );
}

VolkCoreStatus Platform::ReadDigitalInput(
    uint32_t pin,
    int32_t& outputLevel
) const
{
    if (_platformApi.read_digital_input == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.read_digital_input(
        _platformApi.context,
        pin,
        &outputLevel
    );
}

VolkCoreStatus Platform::RegisterDigitalInputInterrupt(
    uint32_t pin,
    VolkCoreDigitalInterruptEdge edge,
    VolkCoreDigitalInterruptCallback callback,
    void* callbackContext
) const
{
    if (_platformApi.register_digital_input_interrupt == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.register_digital_input_interrupt(
        _platformApi.context,
        pin,
        edge,
        callback,
        callbackContext
    );
}

VolkCoreStatus Platform::UnregisterDigitalInputInterrupt(
    uint32_t pin
) const
{
    if (_platformApi.unregister_digital_input_interrupt == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.unregister_digital_input_interrupt(
        _platformApi.context,
        pin
    );
}

VolkCoreStatus Platform::OpenAnalogInput(
    const VolkCoreAnalogInputConfiguration& configuration,
    void*& outputAnalogInput
) const
{
    if (_platformApi.open_analog_input == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.open_analog_input(
        _platformApi.context,
        &configuration,
        &outputAnalogInput
    );
}

VolkCoreStatus Platform::ReadAnalogInput(
    void* analogInput,
    int32_t& outputRawValue
) const
{
    if (_platformApi.read_analog_input == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.read_analog_input(
        _platformApi.context,
        analogInput,
        &outputRawValue
    );
}

void Platform::CloseAnalogInput(void* analogInput) const
{
    if (
        _platformApi.close_analog_input == nullptr ||
        analogInput == nullptr
    )
    {
        return;
    }

    _platformApi.close_analog_input(
        _platformApi.context,
        analogInput
    );
}

VolkCoreStatus Platform::OpenPwmOutput(
    const VolkCorePwmOutputConfiguration& configuration,
    void*& outputPwm
) const
{
    if (_platformApi.open_pwm_output == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.open_pwm_output(
        _platformApi.context,
        &configuration,
        &outputPwm
    );
}

VolkCoreStatus Platform::WritePwmOutput(
    void* pwmOutput,
    uint32_t duty
) const
{
    if (_platformApi.write_pwm_output == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_SUPPORTED;
    }

    return _platformApi.write_pwm_output(
        _platformApi.context,
        pwmOutput,
        duty
    );
}

void Platform::ClosePwmOutput(void* pwmOutput) const
{
    if (
        _platformApi.close_pwm_output == nullptr ||
        pwmOutput == nullptr
    )
    {
        return;
    }

    _platformApi.close_pwm_output(
        _platformApi.context,
        pwmOutput
    );
}

