#include <utility>

#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/LongPressButtonConfig.h>
#include <Input/ButtonStateMachine/States/LongPressState.h>
#include <Input/ButtonStateMachine/States/NoPressState.h>
#include <Input/ButtonStateMachine/States/ReleaseState.h>
#include <Input/ButtonStateMachine/States/StartPressState.h>

LongPressButtonConfig::LongPressButtonConfig(ButtonSubscription subscription)
    : ButtonConfig(subscription)
{
}

ButtonStateGraph LongPressButtonConfig::CreateStateGraph(
    ButtonStateMachine& buttonStateMachine
) const
{
    ButtonStateGraph stateGraph(buttonStateMachine);

    const ButtonStateId noPressStateId =
        stateGraph.AddState<NoPressState>();
    const ButtonStateId startPressStateId =
        stateGraph.AddState<StartPressState>();
    const ButtonStateId LongPressStateId =
        stateGraph.AddState<LongPressState>(longPressDuration,debounceMilliseconds);
    const ButtonStateId releaseStateId =
        stateGraph.AddState<ReleaseState>();

    stateGraph.AddTransition(
        noPressStateId,
        ButtonEventIds::Pressed,
        startPressStateId
    );
    stateGraph.AddTransition(
        startPressStateId,
        ButtonEventIds::Completed,
        LongPressStateId
    );
    stateGraph.AddTransition(
        LongPressStateId,
        ButtonEventIds::ShortPress,
        releaseStateId
    );
    stateGraph.AddTransition(
        LongPressStateId,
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
    return DefaultButtonStateIds::NoPress;
}
