#pragma once

#include <cstdint>

#include "Timing/AsyncDelay.hpp"
#include "volk_core/calibration.h"
#include "volk_core/callbacks.h"
#include "volk_core/status.h"

class Calibration final
{
public:
    Calibration(
        AsyncDelay& asyncDelay,
        const VolkCoreCalibrationConfiguration& configuration
    );
    ~Calibration();

    Calibration(const Calibration&) = delete;
    Calibration& operator=(const Calibration&) = delete;

    VolkCoreStatus Initialize();
    VolkCoreStatus Start(VolkCoreIntegerSubscription onCompleted);
    void Stop();
    bool IsRunning() const;

private:
    static void OnReadTimer(void* context);
    void ReadNext();
    void Complete();
    void WriteLog(const char* message) const;

    AsyncDelay& _asyncDelay;
    const Platform& _platform;
    VolkCoreCalibrationConfiguration _configuration;
    VolkCoreIntegerSubscription _onCompleted{nullptr, nullptr};
    void* _analogInput = nullptr;
    uint32_t _readSubscriptionId = 0;
    uint32_t _currentMeasurement = 0;
    int64_t _sum = 0;
    bool _isRunning = false;
};

