#pragma once

#include <Arduino.h>
#include <Timing/AsyncDelay.h>
#include <Events/Events.h>

class Ldr
{
public:
    Ldr(AsyncDelay& timer,byte pin_arg,unsigned long check_delay_arg = 10, byte analog_read_resolution_arg = 12,adc_attenuation_t analog_set_pin_attenuation_arg = ADC_11db);
    void start(ValueSubscription subscription);
    void set_analog_read_resolution(byte resolution);
    void set_attenuation(adc_attenuation_t attenuation);
    void stop();

private:
    static void on_value_changed(void* context);

    ValueSubscription callback;
    unsigned long check_delay;
    byte pin;
    byte analog_read_resolution;
    AsyncDelay& async_delay;
    adc_attenuation_t adc_attenuation;
    unsigned long subcription_id;
};