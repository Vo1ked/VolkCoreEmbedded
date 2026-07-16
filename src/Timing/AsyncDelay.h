#pragma once
#include <Arduino.h>

class AsyncDelay
{
public:
    using Callback = void (*)(void*);
    
    struct Subscription {
        Callback callback;
        void* context;
    };

    bool EnableLogs;
    AsyncDelay(bool enableLogs = true);

    unsigned long Once(unsigned long delayMilliseconds, Subscription callback,const char* name = nullptr);
    unsigned long Every(unsigned long delayMilliseconds, Subscription callback,const char* name = nullptr);
    void Unsubscribe(unsigned long subscriptionId);
    void Tick();

private:
    struct _subscription
    {
        unsigned long subscriptionId;
        unsigned long delayMilliseconds;
        unsigned long startTimeMilliseconds;
        bool isRepeat;
        Subscription subscription;
        char name[64];
    };

    static const byte MAX_SUBSCRIPTIONS_COUNT = 200;
    static constexpr const char* DEFAULT_NAME = "Subscription #";

    _subscription _subscriptions[MAX_SUBSCRIPTIONS_COUNT];
    byte _subscriptionsCount;
    unsigned long _lastSubscriptionId = 0;

    unsigned long Subscribe(unsigned long delayMilliseconds, Subscription callback, bool isRepeat,const char* name = nullptr);
    void RemoveAt(byte index);
    void SendLogs(const char* message);
};