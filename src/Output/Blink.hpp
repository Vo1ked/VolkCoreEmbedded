#pragma once

#include <cstdint>

#include "Timing/AsyncDelay.hpp"
#include "volk_core/blink.h"
#include "volk_core/status.h"

class Blink final
{
public:
    Blink(
        AsyncDelay& asyncDelay,
        uint32_t pin,
        bool activeHigh
    );
    ~Blink();

    Blink(const Blink&) = delete;
    Blink& operator=(const Blink&) = delete;

    VolkCoreStatus Initialize();

    uint32_t Once(uint64_t onMilliseconds);
    uint32_t Repeat(
        uint32_t repeatCount,
        uint64_t onMilliseconds,
        uint64_t offMilliseconds
    );
    uint32_t Loop(
        uint64_t onMilliseconds,
        uint64_t offMilliseconds
    );

    void Stop();
    VolkCoreStatus SetState(VolkCoreBlinkState state);
    VolkCoreBlinkState GetState() const;

private:
    enum class Mode
    {
        Stopped,
        Once,
        Repeat,
        Loop
    };

    static void OnTimerFinished(void* context);
    void HandleTimerFinished();
    uint32_t ScheduleNext(
        uint64_t delayMilliseconds,
        const char* name
    );

    AsyncDelay& _asyncDelay;
    const Platform& _platform;
    uint32_t _pin;
    bool _activeHigh;
    bool _isInitialized = false;
    Mode _mode = Mode::Stopped;
    VolkCoreBlinkState _currentState =
        VOLK_CORE_BLINK_DISABLED;
    uint64_t _onMilliseconds = 0;
    uint64_t _offMilliseconds = 0;
    uint32_t _timerSubscriptionId = 0;
    uint32_t _completedBlinkCount = 0;
    uint32_t _targetBlinkCount = 0;
};

