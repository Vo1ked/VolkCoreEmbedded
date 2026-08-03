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
    explicit ButtonStateGraph(ButtonStateMachine& button_state_machine_arg);
    ~ButtonStateGraph();

    ButtonStateGraph(const ButtonStateGraph&) = delete;
    ButtonStateGraph& operator=(const ButtonStateGraph&) = delete;
    ButtonStateGraph(ButtonStateGraph&& other) noexcept;
    ButtonStateGraph& operator=(ButtonStateGraph&& other) = delete;

    template<typename StateType, typename... ArgumentTypes>
    ButtonStateId add_state(ArgumentTypes&&... arguments)
    {
        static_assert(
            std::is_base_of<ButtonState, StateType>::value,
            "StateType must inherit from ButtonState"
        );

        if (next_state_id == invalid_button_state_id)
        {
            return invalid_button_state_id;
        }

        const ButtonStateId state_id = next_state_id;
        ++next_state_id;

        StateEntry state_entry;
        state_entry.state_id = state_id;
        state_entry.state = std::make_unique<StateType>(
            button_state_machine,
            std::forward<ArgumentTypes>(arguments)...
        );

        state_entries.push_back(std::move(state_entry));
        return state_id;
    }

    bool add_transition(
        ButtonStateId source_state_id,
        ButtonEventId event_id,
        ButtonStateId target_state_id
    );

private:
    friend class ButtonStateMachine;

    struct StateEntry
    {
    public:
        ButtonStateId state_id = invalid_button_state_id;
        std::unique_ptr<ButtonState> state;
    };

    bool belongs_to(const ButtonStateMachine& button_state_machine_arg) const;
    bool contains_state(ButtonStateId state_id) const;
    bool try_get_target_state_id(
        ButtonStateId source_state_id,
        ButtonEventId event_id,
        ButtonStateId& target_state_id
    ) const;
    ButtonState* find_state(ButtonStateId state_id) const;

    ButtonStateMachine& button_state_machine;
    ButtonStateId next_state_id = 0;
    std::vector<StateEntry> state_entries;
    std::vector<ButtonStateTransition> transitions;
};
