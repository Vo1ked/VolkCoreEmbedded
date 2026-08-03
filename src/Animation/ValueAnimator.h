#pragma once

#include <Arduino.h>
#include <Events/Events.h>
#include <Math/Ease.h>
#include <Timing/AsyncDelay.h>

class ValueAnimator final
{
public:
    ValueAnimator(AsyncDelay& async_delay_arg);
    ~ValueAnimator();


    unsigned long animate(
        float start_value_arg,
        float target_value_arg,
        unsigned long duration_milliseconds_arg,
        EaseType curve_arg,
        ValueSubscription on_change_arg);

    void stop();
    bool is_animating() const;

private:
    static constexpr unsigned long update_interval_milliseconds = 16;

    static void on_animation_tick(void* context);
    void update_value();
    void notify_value(float value) const;

private:
    AsyncDelay& async_delay;
    ValueSubscription on_change;
    float start_value = 0.0f;
    float target_value = 0.0f;
    unsigned long duration_milliseconds = 0;
    unsigned long start_time_milliseconds = 0;
    unsigned long animation_subscription_id = 0;
    EaseType curve = EaseType::Linear;
    bool is_animating_flag = false;
};
