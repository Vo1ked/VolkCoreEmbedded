#include <Input/LDR.h>

LDR::LDR(AsyncDelay& timer,byte pin,unsigned int checkDelay = 10, byte analogReadResolution = 12,adc_attenuation_t analogSetPinAttenuation = ADC_11db)
:_asyncDelay(timer),_pin(pin),_checkDelay(checkDelay),_analogReadResolution(analogReadResolution),_adc_attenuation_t(analogSetPinAttenuation){};

void LDR::Start(ValueSubscription subscription){
    _callback = subscription;
    _subcriptionId = _asyncDelay.Every(_checkDelay,{this,OnValueChange},"LDR Value read");
    analogReadResolution(_analogReadResolution);
    analogSetPinAttenuation(_pin,_adc_attenuation_t);
}

void LDR::Stop(){
    _asyncDelay.Unsubscribe(_subcriptionId);
}

void LDR::OnValueChange(){
    float  rawValue = analogRead(_pin);
    if (_callback.callback != nullptr)
    {
        _callback.callback(_callback.context,rawValue);
    }
    
}