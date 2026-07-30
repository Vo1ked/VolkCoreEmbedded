#include <Output/Blink.h>


Blink::Blink(AsyncDelay& asyncDelay, byte pin)
    : _asyncDelay(asyncDelay),_pin(pin){
        pinMode(_pin, OUTPUT);
}

void Blink::Once(unsigned long onMilliseconds){
    SetState(BlinkState::enabled);
    _delayEventId = _asyncDelay.Once(onMilliseconds,{this,Disable});
}

void Blink::Repeat(unsigned long repeatCount,unsigned long onMilliseconds,unsigned long offMilliseconds){
   if (_delayEventId > 0){
       Stop();
   }

    _onMilliseconds = onMilliseconds;
    _offMilliseconds = offMilliseconds;
    _targetCount = repeatCount;
    SetState(BlinkState::enabled);

    _delayEventId = _asyncDelay.Once(
        _onMilliseconds,
        {this,OnRepeatStateEnded},
        "Repeat Blink On");
}

void Blink::Loop(unsigned long onMilliseconds,unsigned long offMilliseconds)   {
    if (_delayEventId > 0){
        Stop();
    }

    _onMilliseconds = onMilliseconds;
    _offMilliseconds = offMilliseconds;
    _currentState = BlinkState::enabled;
    SetState(_currentState);
    
    _delayEventId = _asyncDelay.Once(
        _onMilliseconds,
        {this,OnLoopStateEnded},
        "Loop Blink On");
}

void Blink::Stop(){
    _asyncDelay.Unsubscribe(_delayEventId);
    _delayEventId = 0;
    _blinkCount = 0;
}

void Disable(void* context){
    Blink* instance = static_cast<Blink*>(context);
    instance->Stop();
}

void Blink::OnLoopStateEnded(void* context){
    Blink* instance = static_cast<Blink*>(context);
    if (instance->_currentState == BlinkState::enabled){
        instance->_currentState = BlinkState::disabled;
        instance->SetState(instance->_currentState);
        instance->_delayEventId = instance->_asyncDelay.Once(
        instance->_offMilliseconds,
        {instance,OnLoopStateEnded},
        "Loop Blink Off");
    }
    else{
        instance->_currentState = BlinkState::enabled;
        instance->SetState(instance->_currentState);
                instance->_delayEventId = instance->_asyncDelay.Once(
        instance->_onMilliseconds,
        {instance,OnLoopStateEnded},
        "Loop Blink On");
    }
}

void Blink::OnRepeatStateEnded(void* context){
    Blink* instance = static_cast<Blink*>(context);
    if (instance->_blinkCount >= instance->_targetCount)
    {
        instance->Stop();
        return;
    }
    

    if (instance->_currentState == BlinkState::enabled){
        instance->_currentState = BlinkState::disabled;
        instance->SetState(instance->_currentState);
        instance->_blinkCount++;
        instance->_delayEventId = instance->_asyncDelay.Once(
        instance->_offMilliseconds,
        {instance,OnRepeatStateEnded},
        "Repeat Blink Off");
    }
    else{
        instance->_currentState = BlinkState::enabled;
        instance->SetState(instance->_currentState);
                instance->_delayEventId = instance->_asyncDelay.Once(
        instance->_onMilliseconds,
        {instance,OnRepeatStateEnded},
        "Repeat Blink On");
    }
}

void Blink::SetState(BlinkState state){
    _currentState = state;
    digitalWrite(_pin, _currentState == BlinkState::enabled ? HIGH : LOW);
}