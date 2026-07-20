#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>

ButtonStateGraph::ButtonStateGraph(ButtonStateMachine& buttonStateMachine)
    : _buttonStateMachine(buttonStateMachine)
{
}

ButtonStateGraph::~ButtonStateGraph() = default;

ButtonStateGraph::ButtonStateGraph(ButtonStateGraph&& other) noexcept
    : _buttonStateMachine(other._buttonStateMachine),
      _nextStateId(other._nextStateId),
      _stateEntries(std::move(other._stateEntries)),
      _transitions(std::move(other._transitions))
{
    other._nextStateId = 0;
}

bool ButtonStateGraph::AddTransition(
    ButtonStateId sourceStateId,
    ButtonStateEventId eventId,
    ButtonStateId targetStateId
)
{
    if (!ContainsState(sourceStateId) || !ContainsState(targetStateId))
    {
        return false;
    }

    for (const ButtonStateTransition& transition : _transitions)
    {
        if (
            transition.sourceStateId == sourceStateId &&
            transition.eventId == eventId
        )
        {
            return false;
        }
    }

    _transitions.push_back(
        {
            sourceStateId,
            eventId,
            targetStateId
        }
    );

    return true;
}

bool ButtonStateGraph::BelongsTo(
    const ButtonStateMachine& buttonStateMachine
) const
{
    return &_buttonStateMachine == &buttonStateMachine;
}

bool ButtonStateGraph::ContainsState(ButtonStateId stateId) const
{
    return FindState(stateId) != nullptr;
}

bool ButtonStateGraph::TryGetTargetStateId(
    ButtonStateId sourceStateId,
    ButtonStateEventId eventId,
    ButtonStateId& targetStateId
) const
{
    for (const ButtonStateTransition& transition : _transitions)
    {
        if (
            transition.sourceStateId == sourceStateId &&
            transition.eventId == eventId
        )
        {
            targetStateId = transition.targetStateId;
            return true;
        }
    }

    return false;
}

ButtonState* ButtonStateGraph::FindState(ButtonStateId stateId) const
{
    for (const StateEntry& stateEntry : _stateEntries)
    {
        if (stateEntry.stateId == stateId)
        {
            return stateEntry.state.get();
        }
    }

    return nullptr;
}
