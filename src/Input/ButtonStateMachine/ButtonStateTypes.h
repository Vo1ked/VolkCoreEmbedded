#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef uint16_t button_state_id_t;
typedef uint16_t button_event_id_t;

#define BUTTON_STATE_ID_INVALID UINT16_MAX

typedef enum button_event_t
{
    BUTTON_EVENT_PRESSED = 0,
    BUTTON_EVENT_COMPLETED = 1,
    BUTTON_EVENT_RELEASED = 2,
    BUTTON_EVENT_SHORT_PRESS = 3,
    BUTTON_EVENT_LONG_PRESS = 4
} button_event_t;

typedef struct button_state_transition_t
{
    button_state_id_t source_state_id;
    button_event_id_t event_id;
    button_state_id_t target_state_id;
} button_state_transition_t;

#ifdef __cplusplus
}

using ButtonStateId = button_state_id_t;
using ButtonEventId = button_event_id_t;
using ButtonStateTransition = button_state_transition_t;

inline constexpr ButtonStateId invalid_button_state_id =
    BUTTON_STATE_ID_INVALID;

namespace button_event_ids
{
inline constexpr ButtonEventId pressed = BUTTON_EVENT_PRESSED;
inline constexpr ButtonEventId completed = BUTTON_EVENT_COMPLETED;
inline constexpr ButtonEventId released = BUTTON_EVENT_RELEASED;
inline constexpr ButtonEventId short_press = BUTTON_EVENT_SHORT_PRESS;
inline constexpr ButtonEventId long_press = BUTTON_EVENT_LONG_PRESS;
}
#endif
