#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class NoPressState final : public ButtonState
{
public:
    explicit NoPressState(ButtonStateMachine& buttonStateMachine);

    void Tick(unsigned long currentMilliseconds) override;
    const char* GetName() const override;
};
