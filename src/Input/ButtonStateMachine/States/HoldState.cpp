#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/States/HoldState.h>

HoldState::HoldState(
    ButtonStateMachine& buttonStateMachine,
    unsigned long debounceMilliseconds
)
    : ButtonState(buttonStateMachine),
      _debounceMilliseconds(debounceMilliseconds)
{
}

void HoldState::Tick(unsigned long currentMilliseconds)
{
    if (_buttonStateMachine.IsPressed())
    {
        return;
    }

    if (
        currentMilliseconds - _data.lastClickStartMilliseconds >=
        _debounceMilliseconds
    )
    {
        RequestTransition(ButtonEventIds::Released);
    }
}

const char* HoldState::GetName() const
{
    return "Hold State";
}
