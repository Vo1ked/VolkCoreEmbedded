#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class LongPressState final : public ButtonState
{
public:
    LongPressState(
        ButtonStateMachine& buttonStateMachine,
        unsigned long durationMilliseconds,
        unsigned long debounceMilliseconds
    );

    void Tick(unsigned long currentMilliseconds) override;
    const char* GetName() const override;

private:
    unsigned long _durationMilliseconds;
    unsigned long _debounceMilliseconds;
};
