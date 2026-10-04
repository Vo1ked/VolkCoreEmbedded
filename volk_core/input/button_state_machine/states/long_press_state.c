#include "volk_core/input/states/long_press_state.h"
#include "volk_core/input/button_state_machine.h"

static void enter(button_state_machine_t *button, button_state_context_t *context) {
	context->local_data.resume_state_id = button_state_machine_get_current_state_id(button);
	context->local_data.release_event_id = BUTTON_EVENT_SHORT_PRESS;
}

static void tick(button_state_machine_t *button, button_state_context_t *context) {
	button_state_context_observe_input(context);
	if (button_state_context_get_press_duration(context) >= context->long_press_milliseconds) {
		button_state_machine_request_transition(button, BUTTON_EVENT_LONG_PRESS);
	} else if (!context->local_data.raw_pressed) {
		button_state_machine_request_transition(button, BUTTON_SIGNAL_RELEASE_STARTED);
	}
}

const button_state_t button_long_press_state = {.id = BUTTON_STATE_WAIT_LONG_PRESS, .name = "Long Press", .enter = enter, .tick = tick};
