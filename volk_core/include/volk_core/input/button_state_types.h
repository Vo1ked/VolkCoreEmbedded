#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef uint16_t button_state_id_t;
typedef uint16_t button_event_id_t;

#define BUTTON_STATE_ID_INVALID UINT16_MAX
#define BUTTON_EVENT_ID_INVALID UINT16_MAX

/* IDs 0..255 are reserved for supplied graphs; custom IDs may start at 256. */
#define BUTTON_CUSTOM_ID_START 256U
typedef enum button_state_id_enum_t { 
	BUTTON_STATE_IDLE = 0,
	BUTTON_STATE_START_PRESS,
	BUTTON_STATE_WAIT_LONG_PRESS,
	BUTTON_STATE_HOLD, 
	BUTTON_STATE_RELEASE 
} button_state_id_enum_t;

/* Existing event values are preserved; supplied graphs publish only gestures. */
typedef enum button_event_t { 
	BUTTON_EVENT_PRESSED = 0, 
	BUTTON_EVENT_COMPLETED = 1, 
	BUTTON_EVENT_RELEASED = 2, 
	BUTTON_EVENT_SHORT_PRESS = 3, 
	BUTTON_EVENT_LONG_PRESS = 4 
} button_event_t;

/* Routing signals used by supplied states; presets do not publish them. */
typedef enum button_state_signal_t { BUTTON_SIGNAL_PRESS_STARTED = 5, BUTTON_SIGNAL_RELEASE_STARTED = 6 } button_state_signal_t;

typedef struct button_state_transition_t {
	button_state_id_t source_state_id;
	button_event_id_t event_id;
	button_state_id_t target_state_id;
	/* false routes a private signal without notifying the application. */
	bool notify_event;
} button_state_transition_t;

#ifdef __cplusplus
}
#endif
