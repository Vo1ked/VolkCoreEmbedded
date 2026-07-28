#pragma once

#include <stdint.h>

using ButtonStateId = uint16_t;
using ButtonEventId = uint16_t;

inline constexpr ButtonStateId InvalidButtonStateId = UINT16_MAX;

namespace ButtonEventIds
{
    inline constexpr ButtonEventId Pressed = 0;
    inline constexpr ButtonEventId Completed = 1;
    inline constexpr ButtonEventId Released = 2;
    inline constexpr ButtonEventId ShortPress = 3;
    inline constexpr ButtonEventId LongPress = 4;
}

namespace DefaultButtonStateIds
{
    inline constexpr ButtonStateId NoPress = 0;
    inline constexpr ButtonStateId StartPress = 1;
    inline constexpr ButtonStateId Hold = 2;
    inline constexpr ButtonStateId Release = 3;
}

struct ButtonStateTransition
{
public:
    ButtonStateId sourceStateId;
    ButtonEventId eventId;
    ButtonStateId targetStateId;
};

