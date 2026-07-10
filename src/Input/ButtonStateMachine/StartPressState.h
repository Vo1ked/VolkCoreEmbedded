#pragma once

#include <Input/ButtonState.h>

class StartPressState final : public ButtonState
{
public:
    explicit StartPressState(ButtonStateMachine& buttonStateMachine);

    void Enter() override;
    void Tick(unsigned long currentMilliseconds) override;
    void OnReleased() override;

private:
    unsigned long _enteredMilliseconds = 0;
};
