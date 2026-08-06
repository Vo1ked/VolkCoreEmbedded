#include <Input/ButtonStateMachine/LongPressButtonConfig.h>

#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/States/HoldState.h>
#include <Input/ButtonStateMachine/States/LongPressState.h>
#include <Input/ButtonStateMachine/States/NoPressState.h>
#include <Input/ButtonStateMachine/States/ReleaseState.h>
#include <Input/ButtonStateMachine/States/StartPressState.h>

namespace long_press_button_state_ids
{
inline constexpr ButtonStateId no_press = 0U;
inline constexpr ButtonStateId start_press = 1U;
inline constexpr ButtonStateId long_press = 2U;
inline constexpr ButtonStateId hold = 3U;
inline constexpr ButtonStateId release = 4U;
}

LongPressButtonConfig::LongPressButtonConfig(
    ButtonSubscription subscription_arg)
    : ButtonConfig(subscription_arg)
{
}

ButtonStateGraph LongPressButtonConfig::create_state_graph(
    ButtonStateMachine& button_state_machine) const
{
    ButtonStateGraph state_graph(button_state_machine);

    const ButtonStateId no_press_state_id =
        state_graph.add_state<NoPressState>();
    const ButtonStateId start_press_state_id =
        state_graph.add_state<StartPressState>();
    const ButtonStateId long_press_state_id =
        state_graph.add_state<LongPressState>(
            long_press_duration,
            debounce_milliseconds);
    const ButtonStateId hold_state_id =
        state_graph.add_state<HoldState>(debounce_milliseconds);
    const ButtonStateId release_state_id =
        state_graph.add_state<ReleaseState>();

    state_graph.add_transition(
        no_press_state_id,
        button_event_ids::pressed,
        start_press_state_id);
    state_graph.add_transition(
        start_press_state_id,
        button_event_ids::completed,
        long_press_state_id);
    state_graph.add_transition(
        long_press_state_id,
        button_event_ids::short_press,
        release_state_id);
    state_graph.add_transition(
        long_press_state_id,
        button_event_ids::long_press,
        hold_state_id);
    state_graph.add_transition(
        hold_state_id,
        button_event_ids::released,
        release_state_id);
    state_graph.add_transition(
        release_state_id,
        button_event_ids::completed,
        no_press_state_id);

    return state_graph;
}

ButtonStateId LongPressButtonConfig::get_start_state_id() const
{
    return long_press_button_state_ids::no_press;
}
