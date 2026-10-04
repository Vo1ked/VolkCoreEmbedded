#include "volk_core/input/states/hold_state.h"
#include "volk_core/input/button_state_machine.h"

static void enter(button_state_machine_t *button, button_state_context_t *context) {
	context->local_data.resume_state_id = button_state_machine_get_current_state_id(button);
	context->local_data.release_event_id = BUTTON_EVENT_RELEASED;
}

static void tick(button_state_machine_t *button, button_state_context_t *context) {
	button_state_context_observe_input(context);
	if (!context->local_data.raw_pressed) {
		button_state_machine_request_transition(button, BUTTON_SIGNAL_RELEASE_STARTED);
	}
}

const button_state_t button_hold_state = {.id = BUTTON_STATE_HOLD, .name = "Hold", .enter = enter, .tick = tick};
