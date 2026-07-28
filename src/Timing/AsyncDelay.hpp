#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "Platform/Platform.hpp"
#include "volk_core/callbacks.h"
#include "volk_core/status.h"

class AsyncDelay final
{
public:
    static constexpr std::size_t MaximumSubscriptionsCount = 200;

    AsyncDelay(
        const VolkCorePlatformApi& platformApi,
        bool enableLogs
    );

    uint32_t ScheduleOnce(
        uint64_t delayMilliseconds,
        VolkCoreSubscription subscription,
        const char* name
    );

    uint32_t ScheduleEvery(
        uint64_t intervalMilliseconds,
        VolkCoreSubscription subscription,
        const char* name
    );

    bool Unsubscribe(uint32_t subscriptionId);
    void Tick();

    uint64_t GetMilliseconds() const;
    const Platform& GetPlatform() const;

private:
    struct SubscriptionEntry
    {
    public:
        uint32_t subscriptionId = 0;
        uint64_t delayMilliseconds = 0;
        uint64_t startTimeMilliseconds = 0;
        bool isRepeated = false;
        VolkCoreSubscription subscription{nullptr, nullptr};
        std::array<char, 64> name{};
    };

    uint32_t Schedule(
        uint64_t delayMilliseconds,
        VolkCoreSubscription subscription,
        bool isRepeated,
        const char* name
    );

    std::size_t FindSubscriptionIndex(uint32_t subscriptionId) const;
    void RemoveAt(std::size_t index);
    void WriteLog(VolkCoreLogLevel level, const char* message) const;

    static constexpr std::size_t InvalidIndex =
        MaximumSubscriptionsCount;

    Platform _platform;
    bool _enableLogs;
    std::array<SubscriptionEntry, MaximumSubscriptionsCount>
        _subscriptions{};
    std::size_t _subscriptionsCount = 0;
    uint32_t _lastSubscriptionId = 0;
};

