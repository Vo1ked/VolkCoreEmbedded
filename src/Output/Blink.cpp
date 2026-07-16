#include <Output/Blink.h>


Blink::Blink(AsyncDelay& asyncDelay)
    : _asyncDelay(asyncDelay){}

void Blink::Start(
    byte pin,
    unsigned long onMilliseconds,
    unsigned long offMilliseconds)
{
    if (_isRunning){
        return;
    }
    
    _isRunning = true;
    _pin = pin;
    _onMilliseconds = onMilliseconds;
    _offMilliseconds = offMilliseconds;

    pinMode(_pin, OUTPUT);

    _isEnabled = true;
    digitalWrite(_pin, HIGH);
    
    _delayEventId = _asyncDelay.Once(
        _onMilliseconds,
        AsyncDelay::Subscription{OnTimerFinished,this},
        "Default Blink On");
}

void Blink::Stop()
{
    _isRunning = false;

    _asyncDelay.Unsubscribe(_delayEventId);

    _isEnabled = false;
    digitalWrite(_pin, LOW);
}

void Blink::OnTimerFinished(void* context)
{
    Blink* instance = static_cast<Blink*>(context);
    instance->SwitchState();
}

void Blink::SwitchState()
{
    if (!_isRunning)
    {
        return;
    }

    _isEnabled = !_isEnabled;

    digitalWrite(
        _pin,
        _isEnabled ? HIGH : LOW);

    _delayEventId = _asyncDelay.Once(
        _isEnabled ? _onMilliseconds : _offMilliseconds,
        AsyncDelay::Subscription{OnTimerFinished,this},
        _isEnabled ? "Default Blink On" : "Default Blink Off");
}