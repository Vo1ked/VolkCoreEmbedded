#include <Input/ButtonStateMachine/ButtonState.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>

ButtonState::ButtonState(ButtonStateMachine& buttonStateMachine)
    : _buttonStateMachine(buttonStateMachine),
      _data(buttonStateMachine.GetLocalData())
{
}

ButtonState::~ButtonState() = default;

void ButtonState::Enter()
{
}

void ButtonState::Exit()
{
    if (_isExitInProgress)
    {
        return;
    }

    _isExitInProgress = true;
    _canBeDisposed = true;
}

void ButtonState::Tick(unsigned long currentMilliseconds)
{
    static_cast<void>(currentMilliseconds);
}

bool ButtonState::CanBeDisposed() const
{
    return _canBeDisposed;
}

void ButtonState::RequestTransition(ButtonStateEventId eventId)
{
    _buttonStateMachine.RequestTransition(eventId);
}

void ButtonState::PrepareForEnter()
{
    _isExitInProgress = false;
    _canBeDisposed = false;
}
