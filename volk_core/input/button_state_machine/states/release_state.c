#include "volk_core/input/states/release_state.h"
#include "volk_core/input/button_state_machine.h"

static void tick(button_state_machine_t *button, button_state_context_t *context) {
	button_state_context_observe_input(context);
	button_local_data_t *data = &context->local_data;
	if (data->raw_pressed) {
		/* A bounce resumes the state that started this release candidate. */
		button_state_machine_set_state(button, data->resume_state_id);
	} else if ((uint32_t)(context->input.milliseconds - data->raw_changed_milliseconds) >= context->debounce_milliseconds) {
		data->last_press_duration_milliseconds = button_state_context_get_press_duration(context);
		data->released_since_milliseconds = data->raw_changed_milliseconds + context->debounce_milliseconds;
		data->pressed = false;
		button_state_machine_request_transition(button, data->release_event_id);
	}
}

const button_state_t button_release_state = {.id = BUTTON_STATE_RELEASE, .name = "Release", .tick = tick};
