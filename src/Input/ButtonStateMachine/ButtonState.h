#pragma once

class ButtonStateMachine;

class ButtonState
{
public:
    explicit ButtonState(ButtonStateMachine& buttonStateMachine);
    virtual ~ButtonState() = default;

    virtual void Enter();
    virtual void Exit();
    virtual void Tick(unsigned long currentMilliseconds);
    virtual void OnPressed();
    virtual void OnReleased();

protected:
    ButtonStateMachine& _buttonStateMachine;
};
