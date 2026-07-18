#pragma once

#include <Arduino.h>

class PWM
{
public:
    struct PWMData{
        public:
        byte Chanel = 0;
        unsigned int FREQ = 1000;
        unsigned int RES = 8;
    };
    PWM(byte Pin,PWMData data = {0,1000,8});
    void SetLevel(byte level);
    
private:
PWMData _data;
    
};

