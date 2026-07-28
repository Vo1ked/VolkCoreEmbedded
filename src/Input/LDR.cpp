#include <Input/LDR.h>

LDR::LDR(AsyncDelay& timer,byte pin,unsigned long checkDelay, byte analogReadResolution,adc_attenuation_t analogSetPinAttenuation)
:_asyncDelay(timer),_pin(pin),_checkDelay(checkDelay),_analogReadResolution(analogReadResolution),_adc_attenuation_t(analogSetPinAttenuation){};

void LDR::Start(ValueSubscription subscription){
    _callback = subscription;
    _subcriptionId = _asyncDelay.Every(_checkDelay,{this, OnValueChanged},"LDR Value read");
    analogReadResolution(_analogReadResolution);
    analogSetPinAttenuation(_pin,_adc_attenuation_t);
}

void LDR::Stop(){
    _asyncDelay.Unsubscribe(_subcriptionId);
}

void LDR::SetAnalogReadResolution(byte resolution){
    _analogReadResolution = resolution;
    analogReadResolution(_analogReadResolution);
}

void LDR::SetAttenuation(adc_attenuation_t attenuation){
    _adc_attenuation_t = attenuation;
    analogSetPinAttenuation(_pin,_adc_attenuation_t);
}


void LDR::OnValueChanged(void* context)
{
    if (context == nullptr)
    {
        return;
    }

    LDR* instance = static_cast<LDR*>(context);
    float rawValue = analogRead(instance->_pin);

    if (instance->_callback.callback != nullptr)
    {
        instance->_callback.callback(
            instance->_callback.context,
            rawValue
        );
    }
}