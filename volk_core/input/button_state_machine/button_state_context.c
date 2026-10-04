#include "volk_core/input/button_state_context.h"

button_state_context_t button_state_context_default_configuration(void) { return (button_state_context_t){.pressed_level = 1U, .debounce_milliseconds = 20U, .long_press_milliseconds = 2000U}; }

bool button_state_context_validate(const button_state_context_t *context) { 
	return context != NULL && context->pressed_level <= 1U 
		&& context->debounce_milliseconds > 0U 
		&& context->debounce_milliseconds <= INT32_MAX; }

void button_state_context_reset(button_state_context_t *context) { 
	context->local_data = (button_local_data_t){
		.raw_pressed = context->input.level == (context->pressed_level != 0U), 
		.raw_changed_milliseconds = context->input.milliseconds, 
		.resume_state_id = BUTTON_STATE_ID_INVALID, 
		.release_event_id = BUTTON_EVENT_ID_INVALID}; 
	}

void button_state_context_observe_input(button_state_context_t *context) {
	const bool raw_pressed = context->input.level == (context->pressed_level != 0U);
	if (raw_pressed != context->local_data.raw_pressed) {
		context->local_data.raw_pressed = raw_pressed;
		context->local_data.raw_changed_milliseconds = context->input.milliseconds;
	}
}

uint32_t button_state_context_get_press_duration(const button_state_context_t *context) {
	if (!context->local_data.pressed) {
		return context->local_data.last_press_duration_milliseconds;
	}
	const uint32_t end = context->local_data.raw_pressed ? context->input.milliseconds : context->local_data.raw_changed_milliseconds;
	const uint32_t elapsed = end - context->local_data.pressed_since_milliseconds;
	return elapsed <= INT32_MAX ? elapsed : 0U;
}
