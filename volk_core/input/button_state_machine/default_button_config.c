#include "volk_core/input/default_button_config.h"
#include "volk_core/input/button_state_machine.h"
#include "volk_core/input/states/hold_state.h"
#include "volk_core/input/states/no_press_state.h"
#include "volk_core/input/states/release_state.h"
#include "volk_core/input/states/start_press_state.h"

static const button_state_t *const states[] = {&button_no_press_state, &button_start_press_state, &button_hold_state, &button_release_state};
static const button_state_transition_t transitions[] = {
	{BUTTON_STATE_IDLE,		 BUTTON_SIGNAL_PRESS_STARTED,	  BUTTON_STATE_START_PRESS, false},
	{BUTTON_STATE_START_PRESS,  BUTTON_EVENT_PRESSED,		  BUTTON_STATE_HOLD,		 true},
	{BUTTON_STATE_HOLD,		 BUTTON_SIGNAL_RELEASE_STARTED, BUTTON_STATE_RELEASE,	 false},
	{BUTTON_STATE_RELEASE,		 BUTTON_EVENT_RELEASED,		  BUTTON_STATE_IDLE,		 true},
};

button_state_graph_t default_button_config_create(void) { return (button_state_graph_t){
	.states = states, 
	.state_count = sizeof(states) / sizeof(states[0]),
	.transitions = transitions, 
	.transition_count = sizeof(transitions) / sizeof(transitions[0]), 
	.start_state_id = BUTTON_STATE_IDLE, 
	.validate_context = button_state_context_validate, 
	.reset_context = button_state_context_reset}; 
}

button_state_machine_config_t button_state_machine_default_configuration(button_adapter_t adapter, button_state_context_t *state_context) { 
	return (button_state_machine_config_t){
		.adapter = adapter, 
		.pull_mode = GPIO_PULL_DOWN, 
		.graph = default_button_config_create(), 
		.state_context = state_context, 
		.maximum_edges_per_tick = 32U, 
		.maximum_transitions_per_tick = 256U, 
		.use_interrupts = true}; }
