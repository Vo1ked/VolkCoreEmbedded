#include <Output/DefaultBlink.h>

DefaultBlink* DefaultBlink::_instance = nullptr;

DefaultBlink::DefaultBlink(
    AsyncDelay& asyncDelay,
    byte pin,
    unsigned long onMilliseconds,
    unsigned long offMilliseconds)
    : _asyncDelay(asyncDelay)
{
    _pin = pin;
    _onMilliseconds = onMilliseconds;
    _offMilliseconds = offMilliseconds;

    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, LOW);

    _instance = this;
}

void DefaultBlink::Start()
{
    _isRunning = true;
    _isLedEnabled = true;

    digitalWrite(_pin, HIGH);

    _asyncDelay.Once(
        _onMilliseconds,
        OnTimerFinished,
        "Default Blink On");
}

void DefaultBlink::Stop()
{
    _isRunning = false;

    _asyncDelay.Unsubscribe(OnTimerFinished);

    _isLedEnabled = false;
    digitalWrite(_pin, LOW);
}

void DefaultBlink::OnTimerFinished()
{
    if (_instance == nullptr)
    {
        return;
    }

    _instance->SwitchState();
}

void DefaultBlink::SwitchState()
{
    if (!_isRunning)
    {
        return;
    }

    _isLedEnabled = !_isLedEnabled;

    digitalWrite(
        _pin,
        _isLedEnabled ? HIGH : LOW);

    _asyncDelay.Once(
        _isLedEnabled ? _onMilliseconds : _offMilliseconds,
        OnTimerFinished,
        _isLedEnabled ? "Default Blink On" : "Default Blink Off");
}