#include <Arduino.h>
#include <Input/ButtonStateMachine.h>
#include <Input/StartPressState.h>

StartPressState::StartPressState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void StartPressState::Enter()
{
    _enteredMilliseconds = millis();
    _buttonStateMachine.InvokeStartPressCallback();
}

void StartPressState::Tick(unsigned long currentMilliseconds)
{
    const unsigned long elapsedMilliseconds = currentMilliseconds - _enteredMilliseconds;

    if (elapsedMilliseconds < _buttonStateMachine.GetHoldMilliseconds())
    {
        return;
    }

    _buttonStateMachine.TransitionToHoldState();
}

void StartPressState::OnReleased()
{
    _buttonStateMachine.TransitionToReleaseState();
}
