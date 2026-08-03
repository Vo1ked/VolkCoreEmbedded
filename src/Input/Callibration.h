#pragma once

#include <Arduino.h>
#include <Timing/AsyncDelay.h>

class Callibration
{
public:
    Callibration(
        AsyncDelay& async_delay_arg,
        byte pin_arg,
        uint dimensions_count_arg,
        unsigned long reed_delay_arg,
        bool enable_logs = false
    );

    using Callback = void (*)(int result);
    void calibrate(Callback on_end = nullptr);

    bool logs_enabled;

private:
    void read_data();
    static void read_data_static(void* context);
    void write_logs(char* message);

    AsyncDelay& async_delay;

    byte pin;
    uint dimensions_count;
    unsigned long reed_delay;
    uint current_read;
    int current_sum;
    Callback callback;
};