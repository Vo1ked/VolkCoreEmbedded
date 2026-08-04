#include <Input/Ldr.h>

Ldr::Ldr(AsyncDelay& timer,byte pin_arg,unsigned long check_delay_arg, byte analog_read_resolution_arg,adc_attenuation_t analog_set_pin_attenuation_arg)
:async_delay(timer),pin(pin_arg),check_delay(check_delay_arg),analog_read_resolution(analog_read_resolution_arg),adc_attenuation(analog_set_pin_attenuation_arg){};

void Ldr::start(ValueSubscription subscription){
    callback = subscription;
    subcription_id = async_delay.every(check_delay,{this, on_value_changed},"LDR Value read");
    analogReadResolution(analog_read_resolution);
    analogSetPinAttenuation(pin,adc_attenuation);
}

void Ldr::stop(){
    async_delay.unsubscribe(subcription_id);
}

void Ldr::set_analog_read_resolution(byte resolution){
    analog_read_resolution = resolution;
    analogReadResolution(analog_read_resolution);
}

void Ldr::set_attenuation(adc_attenuation_t attenuation){
    adc_attenuation = attenuation;
    analogSetPinAttenuation(pin,adc_attenuation);
}


void Ldr::on_value_changed(void* context)
{
    if (context == nullptr)
    {
        return;
    }

    Ldr* instance = static_cast<Ldr*>(context);
    float raw_value = analogRead(instance->pin);

    if (instance->callback.callback != nullptr)
    {
        instance->callback.callback(
            instance->callback.context,
            raw_value
        );
    }
}