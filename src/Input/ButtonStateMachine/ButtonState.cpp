#include <Input/ButtonStateMachine/ButtonState.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>

ButtonState::ButtonState(ButtonStateMachine& button_state_machine_arg)
    : button_state_machine(button_state_machine_arg),
      data(button_state_machine_arg.get_local_data())
{
}

ButtonState::~ButtonState() = default;

void ButtonState::enter()
{
}

void ButtonState::exit()
{
    if (is_exit_in_progress)
    {
        return;
    }

    is_exit_in_progress = true;
    can_be_disposed_flag = true;
}

void ButtonState::tick(unsigned long current_milliseconds)
{
    static_cast<void>(current_milliseconds);
}

bool ButtonState::can_be_disposed() const
{
    return can_be_disposed_flag;
}

void ButtonState::request_transition(ButtonEventId event_id)
{
    button_state_machine.request_transition(event_id);
}

void ButtonState::prepare_for_enter()
{
    is_exit_in_progress = false;
    can_be_disposed_flag = false;
}
