#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/NoPressState.h>

NoPressState::NoPressState(ButtonStateMachine& buttonStateMachine)
    : ButtonState(buttonStateMachine)
{
}

void NoPressState::Tick(unsigned long currentMilliseconds)
{
    static_cast<void>(currentMilliseconds);

    if (_buttonStateMachine.IsPressed())
    {
        RequestTransition(ButtonStateEventIds::Pressed);
    }
}

const char* NoPressState::GetName() const
{
    return "No Press State";
}
