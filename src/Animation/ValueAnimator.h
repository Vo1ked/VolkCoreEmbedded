#pragma once

#include <Arduino.h>
#include <Events/Events.h>
#include <Math/Ease.h>
#include <Timing/AsyncDelay.h>

class ValueAnimator final
{
public:
    explicit ValueAnimator(AsyncDelay& asyncDelay);
    ~ValueAnimator();

    ValueAnimator(const ValueAnimator& other) = delete;
    ValueAnimator& operator=(const ValueAnimator& other) = delete;
    ValueAnimator(ValueAnimator&& other) = delete;
    ValueAnimator& operator=(ValueAnimator&& other) = delete;

    unsigned long Animate(
        float startValue,
        float targetValue,
        unsigned long durationMilliseconds,
        EaseType curve,
        ValueSubscription onChange);

    void Stop();
    bool IsAnimating() const;

private:
    static constexpr unsigned long UPDATE_INTERVAL_MILLISECONDS = 16;

    static void OnAnimationTick(void* context);
    void UpdateValue();
    void NotifyValue(float value) const;

private:
    AsyncDelay& _asyncDelay;
    ValueSubscription _onChange;
    float _startValue = 0.0f;
    float _targetValue = 0.0f;
    unsigned long _durationMilliseconds = 0;
    unsigned long _startTimeMilliseconds = 0;
    unsigned long _animationSubscriptionId = 0;
    EaseType _curve = EaseType::Linear;
    bool _isAnimating = false;
};
