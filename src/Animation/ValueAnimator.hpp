#pragma once

#include <cstdint>

#include "Timing/AsyncDelay.hpp"
#include "volk_core/callbacks.h"
#include "volk_core/ease.h"

class ValueAnimator final
{
public:
    explicit ValueAnimator(AsyncDelay& asyncDelay);
    ~ValueAnimator();

    ValueAnimator(const ValueAnimator&) = delete;
    ValueAnimator& operator=(const ValueAnimator&) = delete;

    uint32_t Animate(
        float startValue,
        float targetValue,
        uint64_t durationMilliseconds,
        VolkCoreEaseType curve,
        VolkCoreValueSubscription onChange
    );

    void Stop();
    bool IsAnimating() const;

private:
    static constexpr uint64_t UpdateIntervalMilliseconds = 16;

    static void OnAnimationTick(void* context);
    void UpdateValue();
    void NotifyValue(float value) const;

    AsyncDelay& _asyncDelay;
    VolkCoreValueSubscription _onChange{nullptr, nullptr};
    float _startValue = 0.0F;
    float _targetValue = 0.0F;
    uint64_t _durationMilliseconds = 0;
    uint64_t _startTimeMilliseconds = 0;
    uint32_t _animationSubscriptionId = 0;
    VolkCoreEaseType _curve = VOLK_CORE_EASE_LINEAR;
    bool _isAnimating = false;
};

