#pragma once

#include <stdint.h>

#include "../../../../button_state_machine/include/Input/ButtonStateMachine/ButtonLocalData.h"
#include "../../../../button_state_machine/include/Input/ButtonStateMachine/ButtonStateTypes.h"

class ButtonStateMachine;

class ButtonState
{
public:
    explicit ButtonState(ButtonStateMachine& button_state_machine_arg);
    virtual ~ButtonState();

    virtual void enter();
    virtual void exit();
    virtual void tick(uint64_t current_milliseconds);
    virtual const char* get_name() const = 0;

    bool can_be_disposed() const;

protected:
    void request_transition(ButtonEventId event_id);

    ButtonStateMachine& button_state_machine;
    ButtonLocalData& data;
    bool is_exit_in_progress = false;
    bool can_be_disposed_flag = false;

private:
    friend class ButtonStateMachine;

    void prepare_for_enter();
};
