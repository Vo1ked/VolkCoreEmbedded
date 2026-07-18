#include <Output/PWM.h>


PWM::PWM(byte pin,PWMData data):_data(data){
    
    ledcSetup(_data.Chanel, _data.FREQ, _data.RES);
    ledcAttachPin(pin, _data.Chanel);
    ledcWrite(_data.Chanel,0);
}

void PWM::SetLevel(byte level){
    ledcWrite(_data.Chanel,level);
}
