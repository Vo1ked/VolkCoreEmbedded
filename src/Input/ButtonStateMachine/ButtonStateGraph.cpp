#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>

ButtonStateGraph::ButtonStateGraph(ButtonStateMachine& button_state_machine_arg)
    : button_state_machine(button_state_machine_arg)
{
}

ButtonStateGraph::~ButtonStateGraph() = default;

ButtonStateGraph::ButtonStateGraph(ButtonStateGraph&& other) noexcept
    : button_state_machine(other.button_state_machine),
      next_state_id(other.next_state_id),
      state_entries(std::move(other.state_entries)),
      transitions(std::move(other.transitions))
{
    other.next_state_id = 0;
}

bool ButtonStateGraph::add_transition(
    ButtonStateId source_state_id,
    ButtonEventId event_id,
    ButtonStateId target_state_id
)
{
    if (!contains_state(source_state_id) || !contains_state(target_state_id))
    {
        return false;
    }

    for (const ButtonStateTransition& transition : transitions)
    {
        if (
            transition.source_state_id == source_state_id &&
            transition.event_id == event_id
        )
        {
            return false;
        }
    }

    transitions.push_back(
        {
            source_state_id,
            event_id,
            target_state_id
        }
    );

    return true;
}

bool ButtonStateGraph::belongs_to(
    const ButtonStateMachine& button_state_machine_arg
) const
{
    return &button_state_machine == &button_state_machine_arg;
}

bool ButtonStateGraph::contains_state(ButtonStateId state_id) const
{
    return find_state(state_id) != nullptr;
}

bool ButtonStateGraph::try_get_target_state_id(
    ButtonStateId source_state_id,
    ButtonEventId event_id,
    ButtonStateId& target_state_id
) const
{
    for (const ButtonStateTransition& transition : transitions)
    {
        if (
            transition.source_state_id == source_state_id &&
            transition.event_id == event_id
        )
        {
            target_state_id = transition.target_state_id;
            return true;
        }
    }

    return false;
}

ButtonState* ButtonStateGraph::find_state(ButtonStateId state_id) const
{
    for (const StateEntry& state_entry : state_entries)
    {
        if (state_entry.state_id == state_id)
        {
            return state_entry.state.get();
        }
    }

    return nullptr;
}
