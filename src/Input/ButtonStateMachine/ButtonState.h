#pragma once

#include <Input/ButtonStateMachine/ButtonLocalData.h>
#include <Input/ButtonStateMachine/ButtonStateTypes.h>

class ButtonStateMachine;

class ButtonState
{
public:
    explicit ButtonState(ButtonStateMachine& buttonStateMachine);
    virtual ~ButtonState();

    virtual void Enter();
    virtual void Exit();
    virtual void Tick(unsigned long currentMilliseconds);
    virtual const char* GetName() const = 0;

    bool CanBeDisposed() const;

protected:
    void RequestTransition(ButtonStateEventId eventId);

    ButtonStateMachine& _buttonStateMachine;
    ButtonLocalData& _data;
    bool _isExitInProgress = false;
    bool _canBeDisposed = false;

private:
    friend class ButtonStateMachine;

    void PrepareForEnter();
};
