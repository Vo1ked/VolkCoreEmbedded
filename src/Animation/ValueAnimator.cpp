#include "Animation/ValueAnimator.hpp"

#include "Math/Ease.hpp"

ValueAnimator::ValueAnimator(AsyncDelay& asyncDelay)
    : _asyncDelay(asyncDelay)
{
}

ValueAnimator::~ValueAnimator()
{
    Stop();
}

uint32_t ValueAnimator::Animate(
    float startValue,
    float targetValue,
    uint64_t durationMilliseconds,
    VolkCoreEaseType curve,
    VolkCoreValueSubscription onChange
)
{
    Stop();

    if (onChange.callback == nullptr)
    {
        return 0;
    }

    _onChange = onChange;
    _startValue = startValue;
    _targetValue = targetValue;
    _durationMilliseconds = durationMilliseconds;
    _curve = curve;

    if (
        _durationMilliseconds == 0 ||
        _startValue == _targetValue
    )
    {
        NotifyValue(_targetValue);
        return 0;
    }

    _startTimeMilliseconds = _asyncDelay.GetMilliseconds();
    _animationSubscriptionId = _asyncDelay.ScheduleEvery(
        UpdateIntervalMilliseconds,
        {this, OnAnimationTick},
        "Value animator"
    );

    if (_animationSubscriptionId == 0)
    {
        return 0;
    }

    _isAnimating = true;
    NotifyValue(_startValue);
    return _animationSubscriptionId;
}

void ValueAnimator::Stop()
{
    if (_animationSubscriptionId != 0)
    {
        _asyncDelay.Unsubscribe(_animationSubscriptionId);
    }

    _animationSubscriptionId = 0;
    _isAnimating = false;
}

bool ValueAnimator::IsAnimating() const
{
    return _isAnimating;
}

void ValueAnimator::OnAnimationTick(void* context)
{
    if (context == nullptr)
    {
        return;
    }

    ValueAnimator* const instance =
        static_cast<ValueAnimator*>(context);
    instance->UpdateValue();
}

void ValueAnimator::UpdateValue()
{
    const uint64_t elapsedMilliseconds =
        _asyncDelay.GetMilliseconds() -
        _startTimeMilliseconds;

    if (elapsedMilliseconds >= _durationMilliseconds)
    {
        Stop();
        NotifyValue(_targetValue);
        return;
    }

    const double normalizedTime =
        static_cast<double>(elapsedMilliseconds) /
        static_cast<double>(_durationMilliseconds);
    const double easedTime = Ease::Get(
        normalizedTime,
        _curve
    );
    const float currentValue =
        _startValue +
        (_targetValue - _startValue) *
        static_cast<float>(easedTime);

    NotifyValue(currentValue);
}

void ValueAnimator::NotifyValue(float value) const
{
    if (_onChange.callback == nullptr)
    {
        return;
    }

    _onChange.callback(_onChange.context, value);
}

