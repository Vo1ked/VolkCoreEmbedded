#include "Input/Ldr.hpp"

Ldr::Ldr(
    AsyncDelay& asyncDelay,
    const VolkCoreLdrConfiguration& configuration
)
    : _asyncDelay(asyncDelay),
      _platform(asyncDelay.GetPlatform()),
      _configuration(configuration)
{
}

Ldr::~Ldr()
{
    Stop();
    _platform.CloseAnalogInput(_analogInput);
    _analogInput = nullptr;
}

VolkCoreStatus Ldr::Initialize()
{
    if (_analogInput != nullptr)
    {
        return VOLK_CORE_STATUS_ALREADY_INITIALIZED;
    }

    return _platform.OpenAnalogInput(
        _configuration.analog_input,
        _analogInput
    );
}

VolkCoreStatus Ldr::Start(
    VolkCoreValueSubscription onValueChanged
)
{
    if (_analogInput == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_INITIALIZED;
    }

    if (onValueChanged.callback == nullptr)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    Stop();
    _onValueChanged = onValueChanged;
    _readSubscriptionId = _asyncDelay.ScheduleEvery(
        _configuration.check_interval_milliseconds,
        {this, OnReadTimer},
        "LDR read"
    );

    return _readSubscriptionId == 0
        ? VOLK_CORE_STATUS_CAPACITY_REACHED
        : VOLK_CORE_STATUS_OK;
}

void Ldr::Stop()
{
    if (_readSubscriptionId != 0)
    {
        _asyncDelay.Unsubscribe(_readSubscriptionId);
    }

    _readSubscriptionId = 0;
    _onValueChanged = {nullptr, nullptr};
}

VolkCoreStatus Ldr::Read(int32_t& outputRawValue)
{
    if (_analogInput == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_INITIALIZED;
    }

    return _platform.ReadAnalogInput(
        _analogInput,
        outputRawValue
    );
}

void Ldr::OnReadTimer(void* context)
{
    if (context == nullptr)
    {
        return;
    }

    Ldr* const instance = static_cast<Ldr*>(context);
    instance->ReadAndNotify();
}

void Ldr::ReadAndNotify()
{
    int32_t rawValue = 0;
    if (Read(rawValue) != VOLK_CORE_STATUS_OK)
    {
        return;
    }

    if (_onValueChanged.callback != nullptr)
    {
        _onValueChanged.callback(
            _onValueChanged.context,
            rawValue
        );
    }
}

