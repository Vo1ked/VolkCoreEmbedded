#include "Output/AcceleratingChasePattern.hpp"

#include <algorithm>

AcceleratingChasePattern::AcceleratingChasePattern(
    const VolkCorePlatformApi& platformApi,
    const VolkCoreAcceleratingChasePatternConfiguration& configuration
)
    : _platform(platformApi),
      _pins(
          configuration.pins,
          configuration.pins + configuration.pins_count
      ),
      _startIntervalMilliseconds(
          configuration.start_interval_milliseconds
      ),
      _intervalStepMilliseconds(
          configuration.interval_step_milliseconds
      ),
      _fineStepThresholdMilliseconds(
          configuration.fine_step_threshold_milliseconds
      ),
      _fineStepDivider(
          std::max(UINT32_C(1), configuration.fine_step_divider)
      ),
      _activeHigh(configuration.active_high)
{
}

AcceleratingChasePattern::~AcceleratingChasePattern()
{
    Stop();
}

VolkCoreStatus AcceleratingChasePattern::Initialize()
{
    if (_isInitialized)
    {
        return VOLK_CORE_STATUS_ALREADY_INITIALIZED;
    }

    if (
        _pins.empty() ||
        _startIntervalMilliseconds == 0 ||
        _intervalStepMilliseconds == 0
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    for (const uint32_t pin : _pins)
    {
        const VolkCoreStatus status =
            _platform.ConfigureDigitalOutput(pin);
        if (status != VOLK_CORE_STATUS_OK)
        {
            return status;
        }
    }

    _isInitialized = true;
    return SetAll(false);
}

VolkCoreStatus AcceleratingChasePattern::Start()
{
    if (!_isInitialized)
    {
        return VOLK_CORE_STATUS_NOT_INITIALIZED;
    }

    StartCycle(_platform.GetMilliseconds());
    return VOLK_CORE_STATUS_OK;
}

void AcceleratingChasePattern::Stop()
{
    _state = State::Stopped;
    if (_isInitialized)
    {
        SetAll(false);
    }
}

void AcceleratingChasePattern::Tick()
{
    if (_state == State::Stopped)
    {
        return;
    }

    const uint64_t currentMilliseconds =
        _platform.GetMilliseconds();
    if (currentMilliseconds < _nextUpdateMilliseconds)
    {
        return;
    }

    switch (_state)
    {
        case State::AllEnabled:
            SetAll(false);
            _state = State::AllDisabled;
            _nextUpdateMilliseconds =
                currentMilliseconds +
                _startIntervalMilliseconds;
            break;

        case State::AllDisabled:
            _state = State::Chase;
            _currentPinIndex = 0;
            _currentIntervalMilliseconds =
                _startIntervalMilliseconds;
            ShowOnly(_currentPinIndex);
            _nextUpdateMilliseconds =
                currentMilliseconds +
                _currentIntervalMilliseconds;
            break;

        case State::Chase:
            ++_currentPinIndex;

            if (_currentPinIndex >= _pins.size())
            {
                _currentPinIndex = 0;
                const uint64_t intervalStep = GetIntervalStep();

                if (
                    intervalStep == 0 ||
                    _currentIntervalMilliseconds <= intervalStep
                )
                {
                    StartCycle(currentMilliseconds);
                    break;
                }

                _currentIntervalMilliseconds -= intervalStep;
            }

            ShowOnly(_currentPinIndex);
            _nextUpdateMilliseconds =
                currentMilliseconds +
                _currentIntervalMilliseconds;
            break;

        case State::Stopped:
            break;
    }
}

VolkCoreStatus AcceleratingChasePattern::SetAll(
    bool isEnabled
)
{
    for (const uint32_t pin : _pins)
    {
        const VolkCoreStatus status =
            _platform.WriteDigitalOutput(
                pin,
                GetOutputLevel(isEnabled)
            );

        if (status != VOLK_CORE_STATUS_OK)
        {
            return status;
        }
    }

    return VOLK_CORE_STATUS_OK;
}

VolkCoreStatus AcceleratingChasePattern::ShowOnly(
    std::size_t pinIndex
)
{
    if (pinIndex >= _pins.size())
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    for (std::size_t i = 0; i < _pins.size(); ++i)
    {
        const VolkCoreStatus status =
            _platform.WriteDigitalOutput(
                _pins[i],
                GetOutputLevel(i == pinIndex)
            );

        if (status != VOLK_CORE_STATUS_OK)
        {
            return status;
        }
    }

    return VOLK_CORE_STATUS_OK;
}

int32_t AcceleratingChasePattern::GetOutputLevel(
    bool isEnabled
) const
{
    return isEnabled == _activeHigh ? 1 : 0;
}

uint64_t AcceleratingChasePattern::GetIntervalStep() const
{
    if (
        _currentIntervalMilliseconds >
        _fineStepThresholdMilliseconds
    )
    {
        return _intervalStepMilliseconds;
    }

    return std::max(
        UINT64_C(1),
        _intervalStepMilliseconds / _fineStepDivider
    );
}

void AcceleratingChasePattern::StartCycle(
    uint64_t currentMilliseconds
)
{
    _currentPinIndex = 0;
    _currentIntervalMilliseconds =
        _startIntervalMilliseconds;
    _state = State::AllEnabled;
    SetAll(true);
    _nextUpdateMilliseconds =
        currentMilliseconds +
        _startIntervalMilliseconds;
}

