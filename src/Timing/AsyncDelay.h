#pragma once
#include <Arduino.h>

class AsyncDelay
{
public:
    using Callback = void (*)();
    bool EnableLogs;
    AsyncDelay(bool enableLogs = true);

    bool Once(unsigned long delayMilliseconds, Callback callback,const char* name = nullptr);
    bool Every(unsigned long delayMilliseconds, Callback callback,const char* name = nullptr);
    void Unsubscribe(Callback callback);
    void Tick();

private:
    struct Subscription
    {
        unsigned long delayMilliseconds;
        unsigned long startTimeMilliseconds;
        bool isRepeat;
        Callback callback;
        char name[64];
    };

    static const byte MAX_SUBSCRIPTIONS_COUNT = 200;
    static constexpr const char* DEFAULT_NAME = "Subscription #";

    bool _enableLogs;
    Subscription _subscriptions[MAX_SUBSCRIPTIONS_COUNT];
    byte _subscriptionsCount;

    bool Subscribe(unsigned long delayMilliseconds, Callback callback, bool isRepeat,const char* name = nullptr);
    void RemoveAt(byte index);
    void SendLogs(char* message);
};