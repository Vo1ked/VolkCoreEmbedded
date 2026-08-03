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
    Blink(AsyncDelay& async_delay_arg,byte pin_arg);

    void once(unsigned long on_milliseconds_arg = 100);
    void repeat(unsigned long repeat_count = 3,unsigned long on_milliseconds_arg = 200,unsigned long off_milliseconds_arg = 200);
    void loop(unsigned long on_milliseconds_arg = 200,unsigned long off_milliseconds_arg = 200);
    void stop();
    void set_state(BlinkState state);
    BlinkState current_state() const { return current_state_value; }

private:
    static void disable(void* context);
    static void on_repeat_state_ended(void* context);
    static void on_loop_state_ended(void* context);

    AsyncDelay& async_delay;
    byte pin;
    BlinkState current_state_value;
    unsigned long on_milliseconds;
    unsigned long off_milliseconds;
    unsigned long delay_event_id = 0;
    unsigned long blink_count = 0;
    unsigned long target_count = 0;
};