#include <utility>

#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/LongPressButtonConfig.h>
#include <Input/ButtonStateMachine/States/LongPressState.h>
#include <Input/ButtonStateMachine/States/NoPressState.h>
#include <Input/ButtonStateMachine/States/ReleaseState.h>
#include <Input/ButtonStateMachine/States/StartPressState.h>
#include <Input/ButtonStateMachine/States/HoldState.h>

namespace LongPressButtonStateIds
{
    inline constexpr ButtonStateId NoPress = 0;
    inline constexpr ButtonStateId StartPress = 1;
    inline constexpr ButtonStateId LongPress = 2;
    inline constexpr ButtonStateId Hold = 3;
    inline constexpr ButtonStateId Release = 4;
}

LongPressButtonConfig::LongPressButtonConfig(ButtonSubscription subscription)
    : ButtonConfig(subscription)
{
}

ButtonStateGraph LongPressButtonConfig::CreateStateGraph(
    ButtonStateMachine& buttonStateMachine
) const
{
    ButtonStateGraph stateGraph(buttonStateMachine);

    const ButtonStateId noPressStateId = stateGraph.AddState<NoPressState>();
    const ButtonStateId startPressStateId = stateGraph.AddState<StartPressState>();
    const ButtonStateId longPressStateId = stateGraph.AddState<LongPressState>(longPressDuration,debounceMilliseconds);
    const ButtonStateId holdStateId = stateGraph.AddState<HoldState>(debounceMilliseconds);
    const ButtonStateId releaseStateId = stateGraph.AddState<ReleaseState>();

    stateGraph.AddTransition(
        noPressStateId,
        ButtonEventIds::Pressed,
        startPressStateId
    );
    stateGraph.AddTransition(
        startPressStateId,
        ButtonEventIds::Completed,
        longPressStateId
    );
    stateGraph.AddTransition(
        longPressStateId,
        ButtonEventIds::ShortPress,
        releaseStateId
    );
    stateGraph.AddTransition(
        longPressStateId,
        ButtonEventIds::LongPress,
        holdStateId
    );

    stateGraph.AddTransition(
        holdStateId,
        ButtonEventIds::LongPress,
        releaseStateId
    );

    stateGraph.AddTransition(
        releaseStateId,
        ButtonEventIds::Completed,
        noPressStateId
    );

    return stateGraph;
}

ButtonStateId LongPressButtonConfig::GetStartStateId() const
{
    return LongPressButtonStateIds::NoPress;
}
