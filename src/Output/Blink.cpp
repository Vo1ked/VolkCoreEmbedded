#include <Output/Blink.h>


Blink::Blink(AsyncDelay& async_delay_arg, byte pin_arg)
    : async_delay(async_delay_arg),pin(pin_arg){
        pinMode(pin, OUTPUT);
}

void Blink::once(unsigned long on_milliseconds_arg){
    set_state(BlinkState::enabled);
    delay_event_id = async_delay.once(on_milliseconds_arg,{this,disable});
}

void Blink::repeat(unsigned long repeat_count,unsigned long on_milliseconds_arg,unsigned long off_milliseconds_arg){
   if (delay_event_id > 0){
       stop();
   }

    on_milliseconds = on_milliseconds_arg;
    off_milliseconds = off_milliseconds_arg;
    target_count = repeat_count;
    set_state(BlinkState::enabled);

    delay_event_id = async_delay.once(
        on_milliseconds,
        {this,on_repeat_state_ended},
        "Repeat Blink On");
}

void Blink::loop(unsigned long on_milliseconds_arg,unsigned long off_milliseconds_arg)   {
    if (delay_event_id > 0){
        stop();
    }

    on_milliseconds = on_milliseconds_arg;
    off_milliseconds = off_milliseconds_arg;
    current_state_value = BlinkState::enabled;
    set_state(current_state_value);
    
    delay_event_id = async_delay.once(
        on_milliseconds,
        {this,on_loop_state_ended},
        "Loop Blink On");
}

void Blink::stop(){
    async_delay.unsubscribe(delay_event_id);
    delay_event_id = 0;
    blink_count = 0;
}

void Blink::disable(void* context){
    Blink* instance = static_cast<Blink*>(context);
    instance->stop();
}

void Blink::on_loop_state_ended(void* context){
    Blink* instance = static_cast<Blink*>(context);
    if (instance->current_state_value == BlinkState::enabled){
        instance->current_state_value = BlinkState::disabled;
        instance->set_state(instance->current_state_value);
        instance->delay_event_id = instance->async_delay.once(
        instance->off_milliseconds,
        {instance,on_loop_state_ended},
        "Loop Blink Off");
    }
    else{
        instance->current_state_value = BlinkState::enabled;
        instance->set_state(instance->current_state_value);
                instance->delay_event_id = instance->async_delay.once(
        instance->on_milliseconds,
        {instance,on_loop_state_ended},
        "Loop Blink On");
    }
}

void Blink::on_repeat_state_ended(void* context){
    Blink* instance = static_cast<Blink*>(context);
    if (instance->blink_count >= instance->target_count)
    {
        instance->stop();
        return;
    }
    

    if (instance->current_state_value == BlinkState::enabled){
        instance->current_state_value = BlinkState::disabled;
        instance->set_state(instance->current_state_value);
        instance->blink_count++;
        instance->delay_event_id = instance->async_delay.once(
        instance->off_milliseconds,
        {instance,on_repeat_state_ended},
        "Repeat Blink Off");
    }
    else{
        instance->current_state_value = BlinkState::enabled;
        instance->set_state(instance->current_state_value);
                instance->delay_event_id = instance->async_delay.once(
        instance->on_milliseconds,
        {instance,on_repeat_state_ended},
        "Repeat Blink On");
    }
}

void Blink::set_state(BlinkState state){
    current_state_value = state;
    digitalWrite(pin, current_state_value == BlinkState::enabled ? HIGH : LOW);
}