#pragma once
#include <Input/ButtonStateMachine/ButtonStateMachine.h>
#include <Input/ButtonStateMachine/ButtonLocalData.h>

class ButtonStateMachine;

class ButtonState
{
public:
    explicit ButtonState(ButtonStateMachine& buttonStateMachine);
    virtual ~ButtonState();

    virtual void Enter();
    virtual void Exit();
    virtual void Tick(unsigned long currentMilliseconds);
    virtual void SetLocalData(ButtonLocalData& data);
    virtual const char* GetName() const = 0;
    virtual bool CanBeDisposed() const;
protected:
    ButtonStateMachine& _buttonStateMachine;
    ButtonLocalData _data;
    bool _stopInProress;
    bool _canBeDisposed;

};
