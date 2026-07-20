#pragma once

#include <Input/ButtonStateMachine/ButtonState.h>

class HoldState final : public ButtonState
{
public:
    explicit HoldState(
        ButtonStateMachine& buttonStateMachine,
        unsigned long debounceMilliseconds = 20
    );

    void Enter() override;
    void Tick(unsigned long currentMilliseconds) override;
    const char* GetName() const override;

private:
    unsigned long _debounceMilliseconds;
    unsigned long _releaseStartedMilliseconds = 0;
    bool _isReleasePending = false;
};
