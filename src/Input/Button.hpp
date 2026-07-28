#pragma once

#include <cstdint>

#include "Platform/Platform.hpp"
#include "volk_core/button.h"
#include "volk_core/status.h"

class Button final
{
public:
    Button(
        const VolkCorePlatformApi& platformApi,
        const VolkCoreButtonConfiguration& configuration,
        VolkCoreButtonSubscription subscription
    );
    ~Button();

    Button(const Button&) = delete;
    Button& operator=(const Button&) = delete;

    VolkCoreStatus Start();
    void Stop();
    void Tick();
    bool IsPressed() const;

private:
    static void OnPinChanged(void* context);
    void CapturePinChange();
    void ProcessPinLevel(
        int32_t pinLevel,
        uint64_t currentMilliseconds
    );
    void ApplyStableLevel(
        int32_t pinLevel,
        uint64_t currentMilliseconds
    );
    void Notify(VolkCoreButtonEvent event) const;

    Platform _platform;
    VolkCoreButtonConfiguration _configuration;
    VolkCoreButtonSubscription _subscription;
    volatile bool _hasPendingPinChange = false;
    bool _isStarted = false;
    bool _isInterruptRegistered = false;
    bool _isPressed = false;
    bool _longPressWasReported = false;
    int32_t _stablePinLevel = 0;
    int32_t _candidatePinLevel = 0;
    uint64_t _candidateSinceMilliseconds = 0;
    uint64_t _pressStartedMilliseconds = 0;
};

