#pragma once

#include <Arduino.h>
#include <Timing/AsyncDelay.h>
#include <Events/Events.h>

class LDR
{
public:
    LDR(AsyncDelay& timer,byte pin,unsigned long checkDelay = 10, byte analogReadResolution = 12,adc_attenuation_t analogSetPinAttenuation = ADC_11db);
    void Start(ValueSubscription Callback);
    void SetAnalogReadResolution(byte resolution);
    void SetAttenuation(adc_attenuation_t attenuation);
    void Stop();

private:
    static void OnValueChanged(void* context);

    ValueSubscription _callback;
    unsigned long _checkDelay;
    byte _pin;
    byte _analogReadResolution;
    AsyncDelay& _asyncDelay;
    adc_attenuation_t _adc_attenuation_t;
    unsigned long _subcriptionId;
};