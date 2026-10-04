#include "volk_core/input/states/start_press_state.h"
#include "volk_core/input/button_state_machine.h"

static void tick(button_state_machine_t *button, button_state_context_t *context) {
	button_state_context_observe_input(context);
	button_local_data_t *data = &context->local_data;
	if (!data->raw_pressed) {
		button_state_machine_set_state(button, BUTTON_STATE_IDLE);
	} else if ((uint32_t)(context->input.milliseconds - data->raw_changed_milliseconds) >= context->debounce_milliseconds) {
		data->pressed = true;
		data->pressed_since_milliseconds = data->raw_changed_milliseconds + context->debounce_milliseconds;
		data->last_click_start_milliseconds = data->pressed_since_milliseconds;
		if (data->total_click_count != UINT32_MAX) {
			++data->total_click_count;
		}
		button_state_machine_request_transition(button, BUTTON_EVENT_PRESSED);
	}
}

const button_state_t button_start_press_state = {.id = BUTTON_STATE_START_PRESS, .name = "Start Press", .tick = tick};
