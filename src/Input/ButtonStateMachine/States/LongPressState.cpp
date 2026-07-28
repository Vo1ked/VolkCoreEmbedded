#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/States/LongPressState.h>

LongPressState::LongPressState(
    ButtonStateMachine& buttonStateMachine,
    unsigned long durationMilliseconds,
    unsigned long debounceMilliseconds

)
    : ButtonState(buttonStateMachine),
      _durationMilliseconds(durationMilliseconds),
      _debounceMilliseconds(debounceMilliseconds)
{
}

void LongPressState::Tick(unsigned long currentMilliseconds)
{
    unsigned int duration = currentMilliseconds - _data.lastClickStartMilliseconds;
    if (!_buttonStateMachine.IsPressed() && duration < _debounceMilliseconds)
    {
        return;
    }

    if (!_buttonStateMachine.IsPressed() && duration >= _debounceMilliseconds)
    {
        RequestTransition(ButtonEventIds::ShortPress);
        return;
    }

    if (duration >= _durationMilliseconds)
    {
        RequestTransition(ButtonEventIds::LongPress);
    }
}

const char* LongPressState::GetName() const
{
    return "Long Press State";
}
