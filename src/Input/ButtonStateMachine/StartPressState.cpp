#include <Arduino.h>

#include <Input/ButtonStateMachine/StartPressState.h>

StartPressState::StartPressState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void StartPressState::Enter()
{
    ++_data.totalClickCount;
    _data.lastClickStartMilliseconds = millis();
    RequestTransition(ButtonEventIds::Completed);
}

const char* StartPressState::GetName() const
{
    return "Start Press State";
}
