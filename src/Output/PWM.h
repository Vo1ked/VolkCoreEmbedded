#pragma once

#include <Arduino.h>

class Pwm
{
public:
    struct PwmData{
        public:
        byte chanel = 0;
        unsigned int freq = 1000;
        unsigned int res = 8;
    };
    Pwm(byte pin,PwmData data_arg = {0,1000,8});
    void set_level(byte level);
    
private:
PwmData data;
    
};
