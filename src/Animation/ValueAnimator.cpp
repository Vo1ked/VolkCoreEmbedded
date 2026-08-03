#include <Animation/ValueAnimator.h>

ValueAnimator::ValueAnimator(AsyncDelay& async_delay_arg)
    : async_delay(async_delay_arg)
{
}

ValueAnimator::~ValueAnimator()
{
    stop();
}

unsigned long ValueAnimator::animate(
    float start_value_arg,
    float target_value_arg,
    unsigned long duration_milliseconds_arg,
    EaseType curve_arg,
    ValueSubscription on_change_arg)
{
    stop();

    if (on_change_arg.callback == nullptr)
    {
        return 0;
    }

    on_change = on_change_arg;
    start_value = start_value_arg;
    target_value = target_value_arg;
    duration_milliseconds = duration_milliseconds_arg;
    curve = curve_arg;

    if (duration_milliseconds == 0 || start_value == target_value)
    {
        notify_value(target_value);
        return 0;
    }

    start_time_milliseconds = millis();
    animation_subscription_id = async_delay.every(
        update_interval_milliseconds,
        {this,on_animation_tick},
        "Value Animator");

    if (animation_subscription_id == 0)
    {
        return 0;
    }

    is_animating_flag = true;
    notify_value(start_value);

    return animation_subscription_id;
}

void ValueAnimator::stop()
{
    if (!is_animating_flag)
    {
        return;
    }

    async_delay.unsubscribe(animation_subscription_id);
    animation_subscription_id = 0;
    is_animating_flag = false;
}

bool ValueAnimator::is_animating() const
{
    return is_animating_flag;
}

void ValueAnimator::on_animation_tick(void* context)
{
    ValueAnimator* instance = static_cast<ValueAnimator*>(context);
    instance->update_value();
}

void ValueAnimator::update_value()
{
    const unsigned long elapsed_milliseconds =
        millis() - start_time_milliseconds;

    if (elapsed_milliseconds >= duration_milliseconds)
    {
        async_delay.unsubscribe(animation_subscription_id);
        animation_subscription_id = 0;
        is_animating_flag = false;
        notify_value(target_value);
        return;
    }

    const double normalized_time =
        static_cast<double>(elapsed_milliseconds) /
        static_cast<double>(duration_milliseconds);

    const double eased_time = Ease::get_ease(normalized_time, curve);
    const float current_value =
        start_value +
        (target_value - start_value) * static_cast<float>(eased_time);

    notify_value(current_value);
}

void ValueAnimator::notify_value(float value) const
{
    on_change.callback(on_change.context, value);
}
