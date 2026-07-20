#include <Input/ButtonStateMachine/ButtonState.h>

ButtonState::ButtonState(ButtonStateMachine& buttonStateMachine)
    : _buttonStateMachine(buttonStateMachine)
{
}

const char* ButtonState::GetName() const
{
    return "ButtonPress";
}

bool ButtonState::CanBeDisposed() const {return _canBeDisposed;}

void ButtonState::Enter(){}

void ButtonState::Exit()
{
    if (_stopInProress)
    {
        return;
    }
    _stopInProress = true;
    _canBeDisposed = true;
}

void ButtonState::Tick(unsigned long currentMilliseconds)
{
    static_cast<void>(currentMilliseconds);
}
void ButtonState::SetLocalData(ButtonLocalData& data){
    _data = data;
}