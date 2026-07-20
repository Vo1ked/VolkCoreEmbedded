#pragma once

#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

#include <Input/ButtonStateMachine/ButtonState.h>
#include <Input/ButtonStateMachine/ButtonStateTypes.h>

class ButtonStateMachine;

class ButtonStateGraph
{
public:
    explicit ButtonStateGraph(ButtonStateMachine& buttonStateMachine);
    ~ButtonStateGraph();

    ButtonStateGraph(const ButtonStateGraph&) = delete;
    ButtonStateGraph& operator=(const ButtonStateGraph&) = delete;
    ButtonStateGraph(ButtonStateGraph&& other) noexcept;
    ButtonStateGraph& operator=(ButtonStateGraph&& other) = delete;

    template<typename StateType, typename... ArgumentTypes>
    ButtonStateId AddState(ArgumentTypes&&... arguments)
    {
        static_assert(
            std::is_base_of<ButtonState, StateType>::value,
            "StateType must inherit from ButtonState"
        );

        if (_nextStateId == InvalidButtonStateId)
        {
            return InvalidButtonStateId;
        }

        const ButtonStateId stateId = _nextStateId;
        ++_nextStateId;

        StateEntry stateEntry;
        stateEntry.stateId = stateId;
        stateEntry.state = std::make_unique<StateType>(
            _buttonStateMachine,
            std::forward<ArgumentTypes>(arguments)...
        );

        _stateEntries.push_back(std::move(stateEntry));
        return stateId;
    }

    bool AddTransition(
        ButtonStateId sourceStateId,
        ButtonStateEventId eventId,
        ButtonStateId targetStateId
    );

private:
    friend class ButtonStateMachine;

    struct StateEntry
    {
    public:
        ButtonStateId stateId = InvalidButtonStateId;
        std::unique_ptr<ButtonState> state;
    };

    bool BelongsTo(const ButtonStateMachine& buttonStateMachine) const;
    bool ContainsState(ButtonStateId stateId) const;
    bool TryGetTargetStateId(
        ButtonStateId sourceStateId,
        ButtonStateEventId eventId,
        ButtonStateId& targetStateId
    ) const;
    ButtonState* FindState(ButtonStateId stateId) const;

    ButtonStateMachine& _buttonStateMachine;
    ButtonStateId _nextStateId = 0;
    std::vector<StateEntry> _stateEntries;
    std::vector<ButtonStateTransition> _transitions;
};
