#pragma once

#include <stdint.h>

using ButtonStateId = uint16_t;
using ButtonStateEventId = uint16_t;

inline constexpr ButtonStateId InvalidButtonStateId = UINT16_MAX;

namespace ButtonStateEventIds
{
    inline constexpr ButtonStateEventId Pressed = 0;
    inline constexpr ButtonStateEventId Completed = 1;
    inline constexpr ButtonStateEventId Released = 2;
    inline constexpr ButtonStateEventId LongPressReached = 3;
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
    ButtonStateEventId eventId;
    ButtonStateId targetStateId;
};

struct DefaultButtonStateConfiguration
{
public:
    unsigned long debounceMilliseconds = 20;
};
