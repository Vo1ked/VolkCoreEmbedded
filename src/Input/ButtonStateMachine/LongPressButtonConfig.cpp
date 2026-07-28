#include <utility>

#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/LongPressButtonConfig.h>
#include <Input/ButtonStateMachine/LongPressState.h>
#include <Input/ButtonStateMachine/NoPressState.h>
#include <Input/ButtonStateMachine/ReleaseState.h>
#include <Input/ButtonStateMachine/StartPressState.h>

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
        ButtonEventIds::Released,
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
