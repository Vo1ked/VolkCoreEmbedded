#pragma once

#include "volk_core/input/button_edge_queue.h"
#include "volk_core/input/button_local_data.h"

#ifdef __cplusplus
extern "C" {
#endif

/* One mutable context per button, shared by all its states. The input transport
 * publishes input; states own local_data. user_data can point to project data. */
typedef struct button_state_context_t {
	button_sample_t input;
	button_local_data_t local_data;
	uint32_t pressed_level;
	uint32_t debounce_milliseconds;
	uint32_t long_press_milliseconds;
	void *user_data;
} button_state_context_t;

button_state_context_t button_state_context_default_configuration(void);
bool button_state_context_validate(const button_state_context_t *context);
void button_state_context_reset(button_state_context_t *context);
/* Call from a state before inspecting raw_pressed/raw_changed_milliseconds. */
void button_state_context_observe_input(button_state_context_t *context);
uint32_t button_state_context_get_press_duration(const button_state_context_t *context);

#ifdef __cplusplus
}
#endif
