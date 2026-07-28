#include "Timing/AsyncDelay.hpp"

#include <cinttypes>
#include <cstdio>

AsyncDelay::AsyncDelay(
    const VolkCorePlatformApi& platformApi,
    bool enableLogs
)
    : _platform(platformApi),
      _enableLogs(enableLogs)
{
}

uint32_t AsyncDelay::ScheduleOnce(
    uint64_t delayMilliseconds,
    VolkCoreSubscription subscription,
    const char* name
)
{
    return Schedule(
        delayMilliseconds,
        subscription,
        false,
        name
    );
}

uint32_t AsyncDelay::ScheduleEvery(
    uint64_t intervalMilliseconds,
    VolkCoreSubscription subscription,
    const char* name
)
{
    return Schedule(
        intervalMilliseconds,
        subscription,
        true,
        name
    );
}

bool AsyncDelay::Unsubscribe(uint32_t subscriptionId)
{
    const std::size_t subscriptionIndex =
        FindSubscriptionIndex(subscriptionId);

    if (subscriptionIndex == InvalidIndex)
    {
        return false;
    }

    char message[96];
    std::snprintf(
        message,
        sizeof(message),
        "Removing subscription %s",
        _subscriptions[subscriptionIndex].name.data()
    );
    WriteLog(VOLK_CORE_LOG_LEVEL_DEBUG, message);

    RemoveAt(subscriptionIndex);
    return true;
}

void AsyncDelay::Tick()
{
    const uint64_t currentTimeMilliseconds =
        _platform.GetMilliseconds();

    std::array<uint32_t, MaximumSubscriptionsCount>
        readySubscriptionIds{};
    std::size_t readySubscriptionsCount = 0;

    for (
        std::size_t i = 0;
        i < _subscriptionsCount;
        ++i
    )
    {
        const SubscriptionEntry& subscription = _subscriptions[i];
        const uint64_t elapsedMilliseconds =
            currentTimeMilliseconds -
            subscription.startTimeMilliseconds;

        if (elapsedMilliseconds < subscription.delayMilliseconds)
        {
            continue;
        }

        readySubscriptionIds[readySubscriptionsCount] =
            subscription.subscriptionId;
        ++readySubscriptionsCount;
    }

    for (
        std::size_t i = 0;
        i < readySubscriptionsCount;
        ++i
    )
    {
        const uint32_t subscriptionId = readySubscriptionIds[i];
        const std::size_t subscriptionIndex =
            FindSubscriptionIndex(subscriptionId);

        if (subscriptionIndex == InvalidIndex)
        {
            continue;
        }

        SubscriptionEntry& subscription =
            _subscriptions[subscriptionIndex];
        const VolkCoreCallback callback =
            subscription.subscription.callback;
        void* const callbackContext =
            subscription.subscription.context;
        const bool isRepeated = subscription.isRepeated;

        if (isRepeated)
        {
            subscription.startTimeMilliseconds =
                currentTimeMilliseconds;
        }
        else
        {
            RemoveAt(subscriptionIndex);
        }

        callback(callbackContext);
    }
}

uint64_t AsyncDelay::GetMilliseconds() const
{
    return _platform.GetMilliseconds();
}

const Platform& AsyncDelay::GetPlatform() const
{
    return _platform;
}

uint32_t AsyncDelay::Schedule(
    uint64_t delayMilliseconds,
    VolkCoreSubscription subscription,
    bool isRepeated,
    const char* name
)
{
    if (subscription.callback == nullptr)
    {
        WriteLog(
            VOLK_CORE_LOG_LEVEL_WARNING,
            "Subscription callback is null"
        );
        return 0;
    }

    if (_subscriptionsCount >= MaximumSubscriptionsCount)
    {
        WriteLog(
            VOLK_CORE_LOG_LEVEL_ERROR,
            "Subscription capacity reached"
        );
        return 0;
    }

    ++_lastSubscriptionId;
    if (_lastSubscriptionId == 0)
    {
        ++_lastSubscriptionId;
    }

    SubscriptionEntry& entry =
        _subscriptions[_subscriptionsCount];
    entry.subscriptionId = _lastSubscriptionId;
    entry.delayMilliseconds = delayMilliseconds;
    entry.startTimeMilliseconds = _platform.GetMilliseconds();
    entry.isRepeated = isRepeated;
    entry.subscription = subscription;

    if (name == nullptr || name[0] == '\0')
    {
        std::snprintf(
            entry.name.data(),
            entry.name.size(),
            "Subscription #%" PRIu32,
            entry.subscriptionId
        );
    }
    else
    {
        std::snprintf(
            entry.name.data(),
            entry.name.size(),
            "%s",
            name
        );
    }

    char message[160];
    std::snprintf(
        message,
        sizeof(message),
        "Scheduled %s at %" PRIu64 " ms with delay %" PRIu64 " ms",
        entry.name.data(),
        entry.startTimeMilliseconds,
        entry.delayMilliseconds
    );
    WriteLog(VOLK_CORE_LOG_LEVEL_DEBUG, message);

    ++_subscriptionsCount;
    return entry.subscriptionId;
}

std::size_t AsyncDelay::FindSubscriptionIndex(
    uint32_t subscriptionId
) const
{
    for (
        std::size_t i = 0;
        i < _subscriptionsCount;
        ++i
    )
    {
        if (_subscriptions[i].subscriptionId == subscriptionId)
        {
            return i;
        }
    }

    return InvalidIndex;
}

void AsyncDelay::RemoveAt(std::size_t index)
{
    if (index >= _subscriptionsCount)
    {
        return;
    }

    for (
        std::size_t i = index;
        i + 1 < _subscriptionsCount;
        ++i
    )
    {
        _subscriptions[i] = _subscriptions[i + 1];
    }

    --_subscriptionsCount;
    _subscriptions[_subscriptionsCount] = SubscriptionEntry{};
}

void AsyncDelay::WriteLog(
    VolkCoreLogLevel level,
    const char* message
) const
{
    if (!_enableLogs)
    {
        return;
    }

    _platform.WriteLog(level, message);
}

