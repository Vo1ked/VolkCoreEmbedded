#pragma once

#include <stdint.h>

using ButtonStateId = uint16_t;
using ButtonEventId = uint16_t;

inline constexpr ButtonStateId invalid_button_state_id = UINT16_MAX;

namespace button_event_ids
{
    inline constexpr ButtonEventId pressed = 0;
    inline constexpr ButtonEventId completed = 1;
    inline constexpr ButtonEventId released = 2;
    inline constexpr ButtonEventId short_press = 3;
    inline constexpr ButtonEventId long_press = 4;
}

struct ButtonStateTransition
{
public:
    ButtonStateId source_state_id;
    ButtonEventId event_id;
    ButtonStateId target_state_id;
};

