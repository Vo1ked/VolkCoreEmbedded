#include <Input/ButtonStateMachine/States/LongPressState.h>

#include <Input/ButtonStateMachine/ButtonStateMachine.h>

LongPressState::LongPressState(
    ButtonStateMachine& button_state_machine_arg,
    uint64_t duration_milliseconds_arg,
    uint64_t debounce_milliseconds_arg)
    : ButtonState(button_state_machine_arg),
      duration_milliseconds(duration_milliseconds_arg),
      debounce_milliseconds(debounce_milliseconds_arg)
{
}

void LongPressState::tick(uint64_t current_milliseconds)
{
    const uint64_t duration =
        current_milliseconds - data.last_click_start_milliseconds;

    if (!button_state_machine.is_pressed() && duration < debounce_milliseconds)
    {
        return;
    }

    if (!button_state_machine.is_pressed())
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
