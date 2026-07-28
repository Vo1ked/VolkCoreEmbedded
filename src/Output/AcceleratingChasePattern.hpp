#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "Platform/Platform.hpp"
#include "volk_core/accelerating_chase_pattern.h"
#include "volk_core/status.h"

class AcceleratingChasePattern final
{
public:
    AcceleratingChasePattern(
        const VolkCorePlatformApi& platformApi,
        const VolkCoreAcceleratingChasePatternConfiguration&
            configuration
    );
    ~AcceleratingChasePattern();

    AcceleratingChasePattern(
        const AcceleratingChasePattern&
    ) = delete;
    AcceleratingChasePattern& operator=(
        const AcceleratingChasePattern&
    ) = delete;

    VolkCoreStatus Initialize();
    VolkCoreStatus Start();
    void Stop();
    void Tick();

private:
    enum class State
    {
        Stopped,
        AllEnabled,
        AllDisabled,
        Chase
    };

    VolkCoreStatus SetAll(bool isEnabled);
    VolkCoreStatus ShowOnly(std::size_t pinIndex);
    int32_t GetOutputLevel(bool isEnabled) const;
    uint64_t GetIntervalStep() const;
    void StartCycle(uint64_t currentMilliseconds);

    Platform _platform;
    std::vector<uint32_t> _pins;
    uint64_t _startIntervalMilliseconds;
    uint64_t _intervalStepMilliseconds;
    uint64_t _fineStepThresholdMilliseconds;
    uint32_t _fineStepDivider;
    bool _activeHigh;
    bool _isInitialized = false;
    State _state = State::Stopped;
    std::size_t _currentPinIndex = 0;
    uint64_t _currentIntervalMilliseconds = 0;
    uint64_t _nextUpdateMilliseconds = 0;
};

