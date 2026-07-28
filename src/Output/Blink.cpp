#include "Output/Blink.hpp"

Blink::Blink(
    AsyncDelay& asyncDelay,
    uint32_t pin,
    bool activeHigh
)
    : _asyncDelay(asyncDelay),
      _platform(asyncDelay.GetPlatform()),
      _pin(pin),
      _activeHigh(activeHigh)
{
}

Blink::~Blink()
{
    Stop();
}

VolkCoreStatus Blink::Initialize()
{
    if (_isInitialized)
    {
        return VOLK_CORE_STATUS_ALREADY_INITIALIZED;
    }

    const VolkCoreStatus configureStatus =
        _platform.ConfigureDigitalOutput(_pin);
    if (configureStatus != VOLK_CORE_STATUS_OK)
    {
        return configureStatus;
    }

    _isInitialized = true;
    return SetState(VOLK_CORE_BLINK_DISABLED);
}

uint32_t Blink::Once(uint64_t onMilliseconds)
{
    if (!_isInitialized)
    {
        return 0;
    }

    Stop();
    _mode = Mode::Once;
    _onMilliseconds = onMilliseconds;

    if (SetState(VOLK_CORE_BLINK_ENABLED) != VOLK_CORE_STATUS_OK)
    {
        _mode = Mode::Stopped;
        return 0;
    }

    return ScheduleNext(_onMilliseconds, "Blink once");
}

uint32_t Blink::Repeat(
    uint32_t repeatCount,
    uint64_t onMilliseconds,
    uint64_t offMilliseconds
)
{
    if (!_isInitialized || repeatCount == 0)
    {
        return 0;
    }

    Stop();
    _mode = Mode::Repeat;
    _targetBlinkCount = repeatCount;
    _completedBlinkCount = 0;
    _onMilliseconds = onMilliseconds;
    _offMilliseconds = offMilliseconds;

    if (SetState(VOLK_CORE_BLINK_ENABLED) != VOLK_CORE_STATUS_OK)
    {
        _mode = Mode::Stopped;
        return 0;
    }

    return ScheduleNext(_onMilliseconds, "Repeat blink on");
}

uint32_t Blink::Loop(
    uint64_t onMilliseconds,
    uint64_t offMilliseconds
)
{
    if (!_isInitialized)
    {
        return 0;
    }

    Stop();
    _mode = Mode::Loop;
    _onMilliseconds = onMilliseconds;
    _offMilliseconds = offMilliseconds;

    if (SetState(VOLK_CORE_BLINK_ENABLED) != VOLK_CORE_STATUS_OK)
    {
        _mode = Mode::Stopped;
        return 0;
    }

    return ScheduleNext(_onMilliseconds, "Loop blink on");
}

void Blink::Stop()
{
    if (_timerSubscriptionId != 0)
    {
        _asyncDelay.Unsubscribe(_timerSubscriptionId);
    }

    _timerSubscriptionId = 0;
    _completedBlinkCount = 0;
    _targetBlinkCount = 0;
    _mode = Mode::Stopped;

    if (_isInitialized)
    {
        SetState(VOLK_CORE_BLINK_DISABLED);
    }
}

VolkCoreStatus Blink::SetState(VolkCoreBlinkState state)
{
    if (!_isInitialized)
    {
        return VOLK_CORE_STATUS_NOT_INITIALIZED;
    }

    const bool isEnabled = state == VOLK_CORE_BLINK_ENABLED;
    const int32_t outputLevel =
        isEnabled == _activeHigh ? 1 : 0;
    const VolkCoreStatus status =
        _platform.WriteDigitalOutput(_pin, outputLevel);

    if (status == VOLK_CORE_STATUS_OK)
    {
        _currentState = state;
    }

    return status;
}

VolkCoreBlinkState Blink::GetState() const
{
    return _currentState;
}

void Blink::OnTimerFinished(void* context)
{
    if (context == nullptr)
    {
        return;
    }

    Blink* const instance = static_cast<Blink*>(context);
    instance->HandleTimerFinished();
}

void Blink::HandleTimerFinished()
{
    _timerSubscriptionId = 0;

    if (_mode == Mode::Stopped)
    {
        return;
    }

    if (_mode == Mode::Once)
    {
        SetState(VOLK_CORE_BLINK_DISABLED);
        _mode = Mode::Stopped;
        return;
    }

    if (_currentState == VOLK_CORE_BLINK_ENABLED)
    {
        SetState(VOLK_CORE_BLINK_DISABLED);

        if (_mode == Mode::Repeat)
        {
            ++_completedBlinkCount;
            if (_completedBlinkCount >= _targetBlinkCount)
            {
                _mode = Mode::Stopped;
                return;
            }
        }

        ScheduleNext(_offMilliseconds, "Blink off");
        return;
    }

    SetState(VOLK_CORE_BLINK_ENABLED);
    ScheduleNext(_onMilliseconds, "Blink on");
}

uint32_t Blink::ScheduleNext(
    uint64_t delayMilliseconds,
    const char* name
)
{
    _timerSubscriptionId = _asyncDelay.ScheduleOnce(
        delayMilliseconds,
        {this, OnTimerFinished},
        name
    );

    if (_timerSubscriptionId == 0)
    {
        _mode = Mode::Stopped;
        SetState(VOLK_CORE_BLINK_DISABLED);
    }

    return _timerSubscriptionId;
}

