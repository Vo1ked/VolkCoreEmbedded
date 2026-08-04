#include <Output/Pwm.h>


Pwm::Pwm(byte pin,PwmData data_arg):data(data_arg){
    
    ledcSetup(data.chanel, data.freq, data.res);
    ledcAttachPin(pin, data.chanel);
    ledcWrite(data.chanel,0);
}

void Pwm::set_level(byte level){
    ledcWrite(data.chanel,level);
}
