#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/States/LongPressState.h>

LongPressState::LongPressState(
    ButtonStateMachine& button_state_machine_arg,
    unsigned long duration_milliseconds_arg,
    unsigned long debounce_milliseconds_arg

)
    : ButtonState(button_state_machine_arg),
      duration_milliseconds(duration_milliseconds_arg),
      debounce_milliseconds(debounce_milliseconds_arg)
{
}

void LongPressState::tick(unsigned long current_milliseconds)
{
    unsigned int duration = current_milliseconds - data.last_click_start_milliseconds;
    if (!button_state_machine.is_pressed() && duration < debounce_milliseconds)
    {
        return;
    }

    if (!button_state_machine.is_pressed() && duration >= debounce_milliseconds)
    {
        request_transition(button_event_ids::short_press);
        return;
    }

    if (duration >= duration_milliseconds)
    {
        request_transition(button_event_ids::long_press);
    }
}

const char* LongPressState::get_name() const
{
    return "Long Press State";
}
