#pragma once

#include <Arduino.h>
#include <Timing/AsyncDelay.h>

class Callibration
{
public:
    Callibration(
        AsyncDelay& asyncDelay,
        byte pin,
        uint dimensionsCount,
        unsigned long reedDelay,
        bool enableLogs = false
    );

    using Callback = void (*)(int result);
    void Calibrate(Callback onEnd = nullptr);

    bool logsEnabled;

private:
    void ReadData();
    static void ReadDataStatic();
    void WriteLogs(char* message);

    static Callibration* _instance;
    AsyncDelay& _asyncDelay;

    byte _pin;
    uint _dimensionsCount;
    unsigned long _reedDelay;
    uint _currentRead;
    int _currentSum;
    Callback _callback;
};