#include "volk_core/input/long_press_button_config.h"
#include "volk_core/input/states/hold_state.h"
#include "volk_core/input/states/long_press_state.h"
#include "volk_core/input/states/no_press_state.h"
#include "volk_core/input/states/release_state.h"
#include "volk_core/input/states/start_press_state.h"

static const button_state_t *const states[] = {&button_no_press_state, &button_start_press_state, &button_long_press_state, &button_hold_state, &button_release_state};
static const button_state_transition_t transitions[] = {
	{BUTTON_STATE_IDLE,			 BUTTON_SIGNAL_PRESS_STARTED,		 BUTTON_STATE_START_PRESS,		 false},
	{BUTTON_STATE_START_PRESS,		 BUTTON_EVENT_PRESSED,			 BUTTON_STATE_WAIT_LONG_PRESS,  true},
	{BUTTON_STATE_WAIT_LONG_PRESS,  BUTTON_SIGNAL_RELEASE_STARTED,	 BUTTON_STATE_RELEASE,			 false},
	{BUTTON_STATE_WAIT_LONG_PRESS,  BUTTON_EVENT_LONG_PRESS,			 BUTTON_STATE_HOLD,			 true},
	{BUTTON_STATE_HOLD,		     BUTTON_SIGNAL_RELEASE_STARTED,	 BUTTON_STATE_RELEASE,			 false},
	{BUTTON_STATE_RELEASE,		     BUTTON_EVENT_SHORT_PRESS,		 BUTTON_STATE_IDLE,			 true},
	{BUTTON_STATE_RELEASE,		     BUTTON_EVENT_RELEASED,			 BUTTON_STATE_IDLE,			 true},
};

static bool validate_context(const button_state_context_t *context) { return button_state_context_validate(context) && context->long_press_milliseconds > 0U && context->long_press_milliseconds <= INT32_MAX; }

button_state_graph_t long_press_button_config_create(void) { 
	return (button_state_graph_t){
		.states = states, 
		.state_count = sizeof(states) / sizeof(states[0]), 
		.transitions = transitions, 
		.transition_count = sizeof(transitions) / sizeof(transitions[0]), 
		.start_state_id = BUTTON_STATE_IDLE, 
		.validate_context = validate_context, 
		.reset_context = button_state_context_reset}; 
	}
