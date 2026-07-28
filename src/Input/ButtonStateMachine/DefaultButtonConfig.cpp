#include <utility>

#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/DefaultButtonConfig.h>
#include <Input/ButtonStateMachine/States/HoldState.h>
#include <Input/ButtonStateMachine/States/NoPressState.h>
#include <Input/ButtonStateMachine/States/ReleaseState.h>
#include <Input/ButtonStateMachine/States/StartPressState.h>

DefaultButtonConfig::DefaultButtonConfig(ButtonSubscription subscription)
    : ButtonConfig(subscription){}

ButtonStateGraph DefaultButtonConfig::CreateStateGraph(
    ButtonStateMachine& buttonStateMachine
) const
{
    ButtonStateGraph stateGraph(buttonStateMachine);

    const ButtonStateId noPressStateId =
        stateGraph.AddState<NoPressState>();
    const ButtonStateId startPressStateId =
        stateGraph.AddState<StartPressState>();
    const ButtonStateId holdStateId =
        stateGraph.AddState<HoldState>(debounceMilliseconds);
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
        holdStateId
    );
    stateGraph.AddTransition(
        holdStateId,
        ButtonEventIds::Released,
        releaseStateId
    );
    stateGraph.AddTransition(
        releaseStateId,
        ButtonEventIds::Completed,
        noPressStateId
    );

    return stateGraph;
}

ButtonStateId DefaultButtonConfig::GetStartStateId() const
{
    return DefaultButtonStateIds::NoPress;
}
