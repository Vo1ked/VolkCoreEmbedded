#include <Animation/ValueAnimator.h>

ValueAnimator::ValueAnimator(AsyncDelay& asyncDelay)
    : _asyncDelay(asyncDelay)
{
}

ValueAnimator::~ValueAnimator()
{
    Stop();
}

unsigned long ValueAnimator::Animate(
    float startValue,
    float targetValue,
    unsigned long durationMilliseconds,
    EaseType curve,
    ValueSubscription onChange)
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

    if (_durationMilliseconds == 0 || _startValue == _targetValue)
    {
        NotifyValue(_targetValue);
        return 0;
    }

    _startTimeMilliseconds = millis();
    _animationSubscriptionId = _asyncDelay.Every(
        UPDATE_INTERVAL_MILLISECONDS,
        {OnAnimationTick, this},
        "Value Animator");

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
    if (!_isAnimating)
    {
        return;
    }

    _asyncDelay.Unsubscribe(_animationSubscriptionId);
    _animationSubscriptionId = 0;
    _isAnimating = false;
}

bool ValueAnimator::IsAnimating() const
{
    return _isAnimating;
}

void ValueAnimator::OnAnimationTick(void* context)
{
    ValueAnimator* instance = static_cast<ValueAnimator*>(context);
    instance->UpdateValue();
}

void ValueAnimator::UpdateValue()
{
    const unsigned long elapsedMilliseconds =
        millis() - _startTimeMilliseconds;

    if (elapsedMilliseconds >= _durationMilliseconds)
    {
        _asyncDelay.Unsubscribe(_animationSubscriptionId);
        _animationSubscriptionId = 0;
        _isAnimating = false;
        NotifyValue(_targetValue);
        return;
    }

    const double normalizedTime =
        static_cast<double>(elapsedMilliseconds) /
        static_cast<double>(_durationMilliseconds);

    const double easedTime = Ease::GetEase(normalizedTime, _curve);
    const float currentValue =
        _startValue +
        (_targetValue - _startValue) * static_cast<float>(easedTime);

    NotifyValue(currentValue);
}

void ValueAnimator::NotifyValue(float value) const
{
    _onChange.callback(_onChange.context, value);
}
