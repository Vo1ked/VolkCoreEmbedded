#include "double_click_config.h"

#include "volk_core/input/button_state_machine.h"
#include "volk_core/input/states/hold_state.h"
#include "volk_core/input/states/no_press_state.h"
#include "volk_core/input/states/release_state.h"
#include "volk_core/input/states/start_press_state.h"

typedef enum custom_state_t { FIRST_HOLD = BUTTON_CUSTOM_ID_START, FIRST_RELEASE, WAIT_SECOND, SECOND_START, SECOND_HOLD, SECOND_RELEASE } custom_state_t;

enum { SECOND_PRESS_STARTED = BUTTON_CUSTOM_ID_START + 2U };

static void hold_enter(button_state_machine_t *button, button_state_context_t *context) {
	/* The common state stores the current custom ID as its bounce return state. */
	button_hold_state.enter(button, context);
	if (button_state_machine_get_current_state_id(button) == SECOND_HOLD) {
		context->local_data.release_event_id = BUTTON_EVENT_DOUBLE_CLICK;
	}
}

static void hold_tick(button_state_machine_t *button, button_state_context_t *context) { button_hold_state.tick(button, context); }

static void release_tick(button_state_machine_t *button, button_state_context_t *context) { button_release_state.tick(button, context); }

static void wait_enter(button_state_machine_t *button, button_state_context_t *context) {
	(void)button;
	double_click_context_t *clicks = context->user_data;
	/* Use confirmed release time even when queued edges are processed later. */
	clicks->wait_started_milliseconds = context->local_data.released_since_milliseconds;
}

static void wait_tick(button_state_machine_t *button, button_state_context_t *context) {
	button_state_context_observe_input(context);
	const double_click_context_t *clicks = context->user_data;
	if ((uint32_t)(context->input.milliseconds - clicks->wait_started_milliseconds) >= clicks->click_window_milliseconds) {
		button_state_machine_request_transition(button, BUTTON_EVENT_SINGLE_CLICK);
	} else if (context->local_data.raw_pressed) {
		button_state_machine_request_transition(button, SECOND_PRESS_STARTED);
	}
}

static void second_start_tick(button_state_machine_t *button, button_state_context_t *context) {
	button_state_context_observe_input(context);
	const double_click_context_t *clicks = context->user_data;
	const button_local_data_t *data = &context->local_data;
	if (!data->raw_pressed) {
		button_state_machine_set_state(button, WAIT_SECOND);
		return;
	}
	const uint32_t confirmation = data->raw_changed_milliseconds + context->debounce_milliseconds;
	if ((uint32_t)(confirmation - clicks->wait_started_milliseconds) >= clicks->click_window_milliseconds) {
		/* This press cannot fit the window: finish the first click, then let the
		 * existing Start Press state treat the current candidate as a new click. */
		if ((uint32_t)(context->input.milliseconds - clicks->wait_started_milliseconds) >= clicks->click_window_milliseconds) {
			button_state_machine_request_transition(button, BUTTON_EVENT_SINGLE_CLICK);
		}
	} else {
		button_start_press_state.tick(button, context);
	}
}

static const button_state_t first_hold = {.id = FIRST_HOLD, .name = "First Hold", .enter = hold_enter, .tick = hold_tick};
static const button_state_t first_release = {.id = FIRST_RELEASE, .name = "First Release", .tick = release_tick};
static const button_state_t wait_second = {.id = WAIT_SECOND, .name = "Wait Second", .enter = wait_enter, .tick = wait_tick};
static const button_state_t second_start = {.id = SECOND_START, .name = "Second Start", .tick = second_start_tick};
static const button_state_t second_hold = {.id = SECOND_HOLD, .name = "Second Hold", .enter = hold_enter, .tick = hold_tick};
static const button_state_t second_release = {.id = SECOND_RELEASE, .name = "Second Release", .tick = release_tick};
static const button_state_t *const states[] = {&button_no_press_state, &button_start_press_state, &first_hold, &first_release, &wait_second, &second_start, &second_hold, &second_release};
static const button_state_transition_t transitions[] = {
	{BUTTON_STATE_IDLE, BUTTON_SIGNAL_PRESS_STARTED, BUTTON_STATE_START_PRESS, false},
	{BUTTON_STATE_START_PRESS, BUTTON_EVENT_PRESSED, FIRST_HOLD, false},
	{FIRST_HOLD, BUTTON_SIGNAL_RELEASE_STARTED, FIRST_RELEASE, false},
	{FIRST_RELEASE, BUTTON_EVENT_RELEASED, WAIT_SECOND, false},
	{WAIT_SECOND, BUTTON_EVENT_SINGLE_CLICK, BUTTON_STATE_IDLE, true},
	{WAIT_SECOND, SECOND_PRESS_STARTED, SECOND_START, false},
	{SECOND_START, BUTTON_EVENT_PRESSED, SECOND_HOLD, false},
	{SECOND_START, BUTTON_EVENT_SINGLE_CLICK, BUTTON_STATE_START_PRESS, true},
	{SECOND_HOLD, BUTTON_SIGNAL_RELEASE_STARTED, SECOND_RELEASE, false},
	{SECOND_RELEASE, BUTTON_EVENT_DOUBLE_CLICK, BUTTON_STATE_IDLE, true},
};

static bool validate_context(const button_state_context_t *context) {
	if (!button_state_context_validate(context) || context->user_data == NULL) {
		return false;
	}
	const double_click_context_t *clicks = context->user_data;
	return clicks->click_window_milliseconds > context->debounce_milliseconds && clicks->click_window_milliseconds <= INT32_MAX - context->debounce_milliseconds;
}

static void reset_context(button_state_context_t *context) {
	button_state_context_reset(context);
	double_click_context_t *clicks = context->user_data;
	clicks->wait_started_milliseconds = 0U;
}

button_state_graph_t double_click_config_create(void) { return (button_state_graph_t){.states = states, .state_count = sizeof(states) / sizeof(states[0]), .transitions = transitions, .transition_count = sizeof(transitions) / sizeof(transitions[0]), .start_state_id = BUTTON_STATE_IDLE, .validate_context = validate_context, .reset_context = reset_context}; }
