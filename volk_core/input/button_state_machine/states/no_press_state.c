#include "volk_core/input/states/no_press_state.h"
#include "volk_core/input/button_state_machine.h"

static void tick(button_state_machine_t *button, button_state_context_t *context) {
	button_state_context_observe_input(context);
	if (context->local_data.raw_pressed) {
		button_state_machine_request_transition(button, BUTTON_SIGNAL_PRESS_STARTED);
	}
}

const button_state_t button_no_press_state = {.id = BUTTON_STATE_IDLE, .name = "No Press", .tick = tick};
