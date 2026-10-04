#pragma once

#include "volk_core/input/button_state_context.h"
#include "volk_core/input/button_state_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct button_state_machine_t button_state_machine_t;
typedef void (*button_state_callback_t)(button_state_machine_t *button, button_state_context_t *context);
typedef button_state_callback_t button_state_tick_callback_t;

/* Immutable state descriptions may be shared. Mutable data lives in state_context. */
typedef struct button_state_t {
	button_state_id_t id;
	const char *name;
	button_state_callback_t enter;
	button_state_tick_callback_t tick;
	button_state_callback_t exit;
} button_state_t;

#ifdef __cplusplus
}
#endif
