#include <Input/Callibration.h>


Callibration::Callibration(
    AsyncDelay& asyncDelay,
    byte pin,      
    uint dimensionsCount,
    unsigned long reedDelay,
    bool enableLogs):
    _asyncDelay(asyncDelay)
{
    _pin = pin;
    _dimensionsCount = dimensionsCount;
    _reedDelay = reedDelay;
    logsEnabled = enableLogs;
}

void Callibration::ReadDataStatic(void* context)
{
    Callibration* instance = static_cast<Callibration*>(context);
    instance->ReadData();
}

void Callibration::ReadData(){
    _currentRead++;
    if (_currentRead > _dimensionsCount)
    {
        int result = _currentSum / _dimensionsCount;
        if (_callback != nullptr)
        {
            _callback(result);
        }
        return;
    }
    _currentSum += analogRead(_pin);
    char message[64];
    snprintf(message,sizeof(message),"Callibration read #%d",_currentRead);
    _asyncDelay.Once(_reedDelay,AsyncDelay::Subscription{ReadDataStatic},message);
}
void Callibration::Calibrate(Callback onEnd){
    _currentSum = 0;
    _currentRead = 0;
    _callback = onEnd;
    ReadData();
}

void Callibration::WriteLogs(char* message){
    if(!logsEnabled) return;

    Serial.println(message);
}