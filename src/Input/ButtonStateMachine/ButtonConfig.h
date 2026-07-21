#pragma once

#include <Input/ButtonStateMachine/ButtonStateTypes.h>

class ButtonStateGraph;
class ButtonStateMachine;

using ButtonStateChangedCallback = void (*)(
    void* context,
    ButtonStateMachine& buttonStateMachine
);

class ButtonConfig
{
public:
    ButtonConfig(
        void* context,
        ButtonStateChangedCallback callback
    );

    virtual ~ButtonConfig();

    ButtonConfig(const ButtonConfig&) = delete;
    ButtonConfig& operator=(const ButtonConfig&) = delete;

    virtual ButtonStateGraph CreateStateGraph(
        ButtonStateMachine& buttonStateMachine
    ) const = 0;

    virtual ButtonStateId GetStartStateId() const = 0;

    void* GetContext() const;
    ButtonStateChangedCallback GetCallback() const;

private:
    void* _context;
    ButtonStateChangedCallback _callback;
};
