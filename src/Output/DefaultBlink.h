#pragma once

#include <Arduino.h>
#include "../Timing/AsyncDelay.h"

class DefaultBlink
{
public:
    DefaultBlink(
        AsyncDelay& asyncDelay,
        byte pin,
        unsigned long onMilliseconds = 250,
        unsigned long offMilliseconds = 750);

    void Start();
    void Stop();
    bool IsRunning() const { return _isRunning; }
    bool IsLedEnabled() const { return _isLedEnabled; }
private:
    static void OnTimerFinished();
    void SwitchState();

private:
    static DefaultBlink* _instance;

    AsyncDelay& _asyncDelay;
    byte _pin;
    unsigned long _onMilliseconds;
    unsigned long _offMilliseconds;
    bool _isRunning = false;
    bool _isLedEnabled = false;
};