#pragma once

#include <Arduino.h>
#include <Timing/AsyncDelay.h>

class Blink
{
public:
    Blink(AsyncDelay& asyncDelay);

    void Start(byte pin,unsigned long onMilliseconds = 250,unsigned long offMilliseconds = 750);
    void Stop();
    bool IsRunning() const { return _isRunning; }
    bool IsEnabled() const { return _isEnabled; }
private:
    static void OnTimerFinished(void* context);
    void SwitchState();

private:
    AsyncDelay& _asyncDelay;
    byte _pin;
    unsigned long _onMilliseconds;
    unsigned long _offMilliseconds;
    unsigned long _delayEventId;
    bool _isRunning = false;
    bool _isEnabled = false;
};