#pragma once

#include <cstdint>
#include <vector>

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
    void SetPublicHandle(VolkCoreButton* publicHandle);

    VolkCoreStatus ConfigureStateGraph(
        const VolkCoreButtonStateGraphConfiguration& configuration
    );
    bool SetState(VolkCoreButtonStateId stateId);
    bool RequestEvent(VolkCoreButtonEventId eventId);
    VolkCoreButtonStateId GetCurrentStateId() const;
    VolkCoreButtonEventId GetCurrentEventId() const;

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
    void DispatchEvent(VolkCoreButtonEvent event);
    bool ContainsState(VolkCoreButtonStateId stateId) const;
    const VolkCoreButtonStateDefinition* FindState(
        VolkCoreButtonStateId stateId
    ) const;
    void ApplyPendingState();

    Platform _platform;
    VolkCoreButton* _publicHandle = nullptr;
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
    std::vector<VolkCoreButtonStateDefinition> _stateDefinitions;
    std::vector<VolkCoreButtonStateTransition> _transitions;
    VolkCoreButtonStateId _startStateId =
        VOLK_CORE_INVALID_BUTTON_STATE_ID;
    VolkCoreButtonStateId _currentStateId =
        VOLK_CORE_INVALID_BUTTON_STATE_ID;
    VolkCoreButtonStateId _pendingStateId =
        VOLK_CORE_INVALID_BUTTON_STATE_ID;
    VolkCoreButtonEventId _currentEventId =
        VOLK_CORE_INVALID_BUTTON_EVENT_ID;
    bool _hasPendingState = false;
};
