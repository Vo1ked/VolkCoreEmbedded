#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/States/NoPressState.h>

NoPressState::NoPressState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void NoPressState::Tick(unsigned long currentMilliseconds)
{
    static_cast<void>(currentMilliseconds);

    if (_buttonStateMachine.IsPressed())
    {
        RequestTransition(ButtonEventIds::Pressed);
    }
}

const char* NoPressState::GetName() const
{
    return "No Press State";
}
