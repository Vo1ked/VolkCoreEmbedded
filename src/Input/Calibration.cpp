#include "Input/Calibration.hpp"

#include <cinttypes>
#include <cstdio>

Calibration::Calibration(
    AsyncDelay& asyncDelay,
    const VolkCoreCalibrationConfiguration& configuration
)
    : _asyncDelay(asyncDelay),
      _platform(asyncDelay.GetPlatform()),
      _configuration(configuration)
{
}

Calibration::~Calibration()
{
    Stop();
    _platform.CloseAnalogInput(_analogInput);
    _analogInput = nullptr;
}

VolkCoreStatus Calibration::Initialize()
{
    if (_analogInput != nullptr)
    {
        return VOLK_CORE_STATUS_ALREADY_INITIALIZED;
    }

    if (_configuration.measurements_count == 0)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    return _platform.OpenAnalogInput(
        _configuration.analog_input,
        _analogInput
    );
}

VolkCoreStatus Calibration::Start(
    VolkCoreIntegerSubscription onCompleted
)
{
    if (_analogInput == nullptr)
    {
        return VOLK_CORE_STATUS_NOT_INITIALIZED;
    }

    if (onCompleted.callback == nullptr)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    Stop();
    _onCompleted = onCompleted;
    _currentMeasurement = 0;
    _sum = 0;
    _isRunning = true;
    _readSubscriptionId = _asyncDelay.ScheduleOnce(
        0,
        {this, OnReadTimer},
        "Calibration first read"
    );

    if (_readSubscriptionId == 0)
    {
        _isRunning = false;
        return VOLK_CORE_STATUS_CAPACITY_REACHED;
    }

    return VOLK_CORE_STATUS_OK;
}

void Calibration::Stop()
{
    if (_readSubscriptionId != 0)
    {
        _asyncDelay.Unsubscribe(_readSubscriptionId);
    }

    _readSubscriptionId = 0;
    _isRunning = false;
}

bool Calibration::IsRunning() const
{
    return _isRunning;
}

void Calibration::OnReadTimer(void* context)
{
    if (context == nullptr)
    {
        return;
    }

    Calibration* const instance =
        static_cast<Calibration*>(context);
    instance->_readSubscriptionId = 0;
    instance->ReadNext();
}

void Calibration::ReadNext()
{
    if (!_isRunning)
    {
        return;
    }

    int32_t rawValue = 0;
    const VolkCoreStatus readStatus =
        _platform.ReadAnalogInput(_analogInput, rawValue);
    if (readStatus != VOLK_CORE_STATUS_OK)
    {
        WriteLog("Calibration ADC read failed");
        Stop();
        return;
    }

    _sum += rawValue;
    ++_currentMeasurement;

    char message[96];
    std::snprintf(
        message,
        sizeof(message),
        "Calibration measurement %" PRIu32 " of %" PRIu32,
        _currentMeasurement,
        _configuration.measurements_count
    );
    WriteLog(message);

    if (
        _currentMeasurement >=
        _configuration.measurements_count
    )
    {
        Complete();
        return;
    }

    _readSubscriptionId = _asyncDelay.ScheduleOnce(
        _configuration.read_interval_milliseconds,
        {this, OnReadTimer},
        "Calibration read"
    );

    if (_readSubscriptionId == 0)
    {
        Stop();
    }
}

void Calibration::Complete()
{
    const int32_t result = static_cast<int32_t>(
        _sum / _configuration.measurements_count
    );
    const VolkCoreIntegerSubscription onCompleted =
        _onCompleted;

    _readSubscriptionId = 0;
    _isRunning = false;

    if (onCompleted.callback != nullptr)
    {
        onCompleted.callback(onCompleted.context, result);
    }
}

void Calibration::WriteLog(const char* message) const
{
    if (!_configuration.enable_logs)
    {
        return;
    }

    _platform.WriteLog(VOLK_CORE_LOG_LEVEL_DEBUG, message);
}
