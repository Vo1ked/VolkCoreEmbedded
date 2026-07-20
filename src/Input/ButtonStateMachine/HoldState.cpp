#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/HoldState.h>

HoldState::HoldState(
    ButtonStateMachine& buttonStateMachine,
    unsigned long debounceMilliseconds
)
    : ButtonState(buttonStateMachine),
      _debounceMilliseconds(debounceMilliseconds)
{
}

void HoldState::Enter()
{
    _releaseStartedMilliseconds = 0;
    _isReleasePending = false;
}

void HoldState::Tick(unsigned long currentMilliseconds)
{
    if (_buttonStateMachine.IsPressed())
    {
        _isReleasePending = false;
        return;
    }

    if (!_isReleasePending)
    {
        _releaseStartedMilliseconds = currentMilliseconds;
        _isReleasePending = true;
        return;
    }

    if (
        currentMilliseconds - _releaseStartedMilliseconds >=
        _debounceMilliseconds
    )
    {
        RequestTransition(ButtonStateEventIds::Released);
    }
}

const char* HoldState::GetName() const
{
    return "Hold State";
}
