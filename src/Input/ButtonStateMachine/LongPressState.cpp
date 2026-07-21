#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/LongPressState.h>

LongPressState::LongPressState(
    ButtonStateMachine& buttonStateMachine,
    unsigned long durationMilliseconds
)
    : ButtonState(buttonStateMachine),
      _durationMilliseconds(durationMilliseconds)
{
}

void LongPressState::Tick(unsigned long currentMilliseconds)
{
    if (!_buttonStateMachine.IsPressed())
    {
        RequestTransition(ButtonStateEventIds::Released);
        return;
    }

    if (
        currentMilliseconds - _data.lastClickStartMilliseconds >=
        _durationMilliseconds
    )
    {
        RequestTransition(ButtonStateEventIds::LongPressReached);
    }
}

const char* LongPressState::GetName() const
{
    return "Long Press State";
}
