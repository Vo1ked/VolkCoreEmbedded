#pragma once

#include <Arduino.h>
#include <Timing/AsyncDelay.h>

enum BlinkState{
    enabled = 0,
    disabled
};

class Blink
{
public:
    Blink(AsyncDelay& asyncDelay,byte pin);

    void Once(unsigned long onMilliseconds = 100);
    void Repeat(unsigned long repeatCount = 3,unsigned long onMilliseconds = 200,unsigned long offMilliseconds = 200);
    void Loop(unsigned long onMilliseconds = 200,unsigned long offMilliseconds = 200);
    void Stop();
    void SetState(BlinkState state);
    BlinkState CurrentState() const { return _currentState; }

private:
    static void Disable(void* context);
    static void OnRepeatStateEnded(void* context);
    static void OnLoopStateEnded(void* context);

    AsyncDelay& _asyncDelay;
    byte _pin;
    BlinkState _currentState;
    unsigned long _onMilliseconds;
    unsigned long _offMilliseconds;
    unsigned long _delayEventId = 0;
    unsigned long _blinkCount = 0;
    unsigned long _targetCount = 0;
};