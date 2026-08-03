#include <Input/Callibration.h>


Callibration::Callibration(
    AsyncDelay& async_delay_arg,
    byte pin_arg,      
    uint dimensions_count_arg,
    unsigned long reed_delay_arg,
    bool enable_logs):
    async_delay(async_delay_arg)
{
    pin = pin_arg;
    dimensions_count = dimensions_count_arg;
    reed_delay = reed_delay_arg;
    logs_enabled = enable_logs;
}

void Callibration::read_data_static(void* context)
{
    Callibration* instance = static_cast<Callibration*>(context);
    instance->read_data();
}

void Callibration::read_data(){
    current_read++;
    if (current_read > dimensions_count)
    {
        int result = current_sum / dimensions_count;
        if (callback != nullptr)
        {
            callback(result);
        }
        return;
    }
    current_sum += analogRead(pin);
    char message[64];
    snprintf(message,sizeof(message),"Callibration read #%d",current_read);
    async_delay.once(reed_delay,{this,read_data_static},message);
}
void Callibration::calibrate(Callback on_end){
    current_sum = 0;
    current_read = 0;
    callback = on_end;
    read_data();
}

void Callibration::write_logs(char* message){
    if(!logs_enabled) return;

    Serial.println(message);
}