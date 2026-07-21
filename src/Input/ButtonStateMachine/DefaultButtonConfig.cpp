#include <utility>

#include <Input/ButtonStateMachine/ButtonStateGraph.h>
#include <Input/ButtonStateMachine/DefaultButtonConfig.h>
#include <Input/ButtonStateMachine/HoldState.h>
#include <Input/ButtonStateMachine/NoPressState.h>
#include <Input/ButtonStateMachine/ReleaseState.h>
#include <Input/ButtonStateMachine/StartPressState.h>

DefaultButtonConfig::DefaultButtonConfig(
    void* context,
    ButtonStateChangedCallback callback
)
    : ButtonConfig(context, callback)
{
}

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
        ButtonStateEventIds::Pressed,
        startPressStateId
    );
    stateGraph.AddTransition(
        startPressStateId,
        ButtonStateEventIds::Completed,
        holdStateId
    );
    stateGraph.AddTransition(
        holdStateId,
        ButtonStateEventIds::Released,
        releaseStateId
    );
    stateGraph.AddTransition(
        releaseStateId,
        ButtonStateEventIds::Completed,
        noPressStateId
    );

    return stateGraph;
}

ButtonStateId DefaultButtonConfig::GetStartStateId() const
{
    return DefaultButtonStateIds::NoPress;
}
