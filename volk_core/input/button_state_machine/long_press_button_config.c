#include "volk_core/input/long_press_button_config.h"
#include "volk_core/input/states/no_press_state.h"
#include "volk_core/input/states/start_press_state.h"
#include "volk_core/input/states/long_press_state.h"
#include "volk_core/input/states/hold_state.h"
#include "volk_core/input/states/release_state.h"
static const button_state_t *const states[] = {&button_no_press_state, &button_start_press_state, &button_long_press_state, &button_hold_state, &button_release_state};
static const button_state_transition_t transitions[] = {
{BUTTON_STATE_IDLE, BUTTON_EVENT_PRESSED, BUTTON_STATE_START_PRESS},
{BUTTON_STATE_START_PRESS, BUTTON_EVENT_COMPLETED, BUTTON_STATE_WAIT_LONG_PRESS},
{BUTTON_STATE_WAIT_LONG_PRESS, BUTTON_EVENT_SHORT_PRESS, BUTTON_STATE_RELEASE},
{BUTTON_STATE_WAIT_LONG_PRESS, BUTTON_EVENT_LONG_PRESS, BUTTON_STATE_HOLD},
{BUTTON_STATE_HOLD, BUTTON_EVENT_RELEASED, BUTTON_STATE_RELEASE},
{BUTTON_STATE_RELEASE, BUTTON_EVENT_COMPLETED, BUTTON_STATE_IDLE},
};
button_state_graph_t long_press_button_config_create(void) { return (button_state_graph_t){.states = states, .state_count = sizeof(states) / sizeof(states[0]), .transitions = transitions, .transition_count = sizeof(transitions) / sizeof(transitions[0]), .start_state_id = BUTTON_STATE_IDLE}; }
