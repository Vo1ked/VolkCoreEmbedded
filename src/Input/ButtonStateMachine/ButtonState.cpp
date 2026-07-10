#include <Input/ButtonState.h>

ButtonState::ButtonState(ButtonStateMachine& buttonStateMachine)
    : _buttonStateMachine(buttonStateMachine)
{
}

void ButtonState::Enter()
{
}

void ButtonState::Exit()
{
}

void ButtonState::Tick(unsigned long currentMilliseconds)
{
    static_cast<void>(currentMilliseconds);
}

void ButtonState::OnPressed()
{
}

void ButtonState::OnReleased()
{
}
