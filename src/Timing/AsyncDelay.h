#pragma once
#include <Arduino.h>
#include <Events\Events.h>

class AsyncDelay
{
public:
    bool enable_logs;
    AsyncDelay(bool enable_logs_arg = true);

    unsigned long once(unsigned long delay_milliseconds, Subscription callback,const char* name = nullptr);
    unsigned long every(unsigned long delay_milliseconds, Subscription callback,const char* name = nullptr);
    void unsubscribe(unsigned long subscription_id);
    void tick();

private:
    struct AsyncDelaySubscription
    {
        unsigned long subscription_id;
        unsigned long delay_milliseconds;
        unsigned long start_time_milliseconds;
        bool is_repeat;
        Subscription subscription;
        char name[64];
    };

    static const byte max_subscriptions_count = 200;
    static constexpr const char* default_name = "Subscription #";

    AsyncDelaySubscription subscriptions[max_subscriptions_count];
    byte subscriptions_count;
    unsigned long last_subscription_id = 0;

    unsigned long subscribe(unsigned long delay_milliseconds, Subscription callback, bool is_repeat,const char* name = nullptr);
    void remove_at(byte index);
    void send_logs(const char* message);
};