#include "volk_core/input/button_state_machine.h"

#include <stdio.h>

static const char *const log_tag = "button";
static const button_state_machine_methods_t methods = {
	.start = button_state_machine_start,
	.stop = button_state_machine_stop,
	.tick = button_state_machine_tick,
	.set_state = button_state_machine_set_state,
	.request_transition = button_state_machine_request_transition,
	.is_started = button_state_machine_is_started,
	.is_pressed = button_state_machine_is_pressed,
	.get_current_state_id = button_state_machine_get_current_state_id,
	.get_current_event_id = button_state_machine_get_current_event_id,
	.get_current_state_name = button_state_machine_get_current_state_name,
};

static void log_message(const button_state_machine_config_t *configuration, const char *text) {
	if (configuration->enable_logs && configuration->logger != NULL) {
		logger_log(configuration->logger, log_tag, text);
	}
}

static button_result_t fail(button_state_machine_t *button, const char *text, button_result_t result) {
	button->last_result = result;
	if (button->in_state_callback) {
		button->callback_result = result;
	}
	if (button->configuration.enable_logs && button->configuration.logger != NULL) {
		char message[112];
		snprintf(message, sizeof(message), "%s (result: %d)", text, (int)result);
		logger_error(button->configuration.logger, log_tag, message);
	}
	return result;
}

static button_result_t access_result(const button_state_machine_t *button, bool require_started) {
	if (button == NULL || !button->initialized) {
		return BUTTON_RESULT_NOT_INITIALIZED;
	}
	if (button->processing) {
		return BUTTON_RESULT_BUSY;
	}
	return require_started && !button->started ? BUTTON_RESULT_INVALID_STATE : BUTTON_RESULT_OK;
}

static void notify_event(button_state_machine_t *button, button_event_id_t event_id) {
	button->current_event_id = event_id;
	button->notifying = true;
	if (button->configuration.event_subscription.callback != NULL) {
		button->configuration.event_subscription.callback(button->configuration.event_subscription.context, button, event_id);
	}
	button->notifying = false;
}

static void exit_current_state(button_state_machine_t *button) {
	if (button->current_state != NULL && button->current_state->exit != NULL) {
		button->current_state->exit(button, button->configuration.state_context);
	}
}

static button_result_t stop_after_error(button_state_machine_t *button, const char *text, button_result_t result) {
	const button_result_t stop_result = button_input_stop(&button->input);
	if (stop_result != BUTTON_RESULT_OK) {
		fail(button, "Interrupt cleanup failed; call stop again", stop_result);
	}
	exit_current_state(button);
	button->started = false;
	button->current_state = NULL;
	button->has_pending_state = false;
	return fail(button, text, result);
}

static button_result_t settle_transitions(button_state_machine_t *button) {
	while (button->has_pending_state) {
		if (button->transitions_remaining == 0U) {
			return stop_after_error(button, "State transition budget exhausted; button stopped", BUTTON_RESULT_TRANSITION_LIMIT);
		}
		--button->transitions_remaining;
		const button_state_t *target = button_state_graph_find_state(&button->configuration.graph, button->pending_state_id);
		const button_event_id_t event_id = button->pending_event_id;
		button->has_pending_state = false;
		if (target == NULL) {
			return stop_after_error(button, "State missing; graph must remain immutable", BUTTON_RESULT_INVALID_STATE);
		}
		char message[128];
		if (event_id == BUTTON_EVENT_ID_INVALID) {
			snprintf(message, sizeof(message), "State %s -> %s", button_state_machine_get_current_state_name(button), target->name != NULL ? target->name : "Unnamed");
		} else {
			snprintf(message, sizeof(message), "State %s -> %s; event: %u", button_state_machine_get_current_state_name(button), target->name != NULL ? target->name : "Unnamed", (unsigned int)event_id);
		}
		log_message(&button->configuration, message);
		if (event_id != BUTTON_EVENT_ID_INVALID) {
			notify_event(button, event_id);
		}
		exit_current_state(button);
		button->current_state = target;
		button->callback_result = BUTTON_RESULT_OK;
		button->in_state_callback = true;
		if (target->enter != NULL) {
			target->enter(button, button->configuration.state_context);
		}
		button->in_state_callback = false;
		if (button->callback_result != BUTTON_RESULT_OK) {
			return stop_after_error(button, "State enter failed; button stopped", button->callback_result);
		}
	}
	return BUTTON_RESULT_OK;
}

/* A transition is deferred until the state callback returns. The next state
 * receives the same context and may act immediately on the same input. */
static button_result_t dispatch_input(button_state_machine_t *button) {
	for (;;) {
		const size_t before = button->transitions_remaining;
		button->callback_result = BUTTON_RESULT_OK;
		button->in_state_callback = true;
		if (button->current_state != NULL && button->current_state->tick != NULL) {
			button->current_state->tick(button, button->configuration.state_context);
		}
		button->in_state_callback = false;
		if (button->callback_result != BUTTON_RESULT_OK) {
			return stop_after_error(button, "State tick failed; button stopped", button->callback_result);
		}
		const button_result_t result = settle_transitions(button);
		if (result != BUTTON_RESULT_OK || before == button->transitions_remaining) {
			return result;
		}
	}
}

button_result_t button_state_machine_init(button_state_machine_t *button, const button_state_machine_config_t *configuration) {
	if (button == NULL || configuration == NULL) {
		return BUTTON_RESULT_INVALID_ARGUMENT;
	}
	if (button->initialized || button->processing) {
		return BUTTON_RESULT_BUSY;
	}
	if (configuration->state_context == NULL || configuration->maximum_edges_per_tick == 0U || configuration->maximum_transitions_per_tick == 0U || !button_state_graph_validate(&configuration->graph)) {
		button->configuration = *configuration;
		return fail(button, "Invalid configuration/graph", BUTTON_RESULT_INVALID_ARGUMENT);
	}
	if (configuration->graph.validate_context != NULL && !configuration->graph.validate_context(configuration->state_context)) {
		button->configuration = *configuration;
		return fail(button, "Invalid state context", BUTTON_RESULT_INVALID_ARGUMENT);
	}
	button_input_t input = {0};
	const button_result_t result = button_input_init(&input, configuration->adapter, configuration->pull_mode, configuration->use_interrupts);
	if (result != BUTTON_RESULT_OK) {
		button->configuration = *configuration;
		return fail(button, "Input initialization failed", result);
	}
	*button = (button_state_machine_t){.methods = &methods, .configuration = *configuration, .input = input, .initialized = true, .current_event_id = BUTTON_EVENT_ID_INVALID};
	log_message(&button->configuration, "Initialized");
	return BUTTON_RESULT_OK;
}

button_result_t button_state_machine_start(button_state_machine_t *button) {
	const button_result_t access = access_result(button, false);
	if (access != BUTTON_RESULT_OK) {
		return access;
	}
	if (button->started || button->input.interrupts_started) {
		return BUTTON_RESULT_INVALID_STATE;
	}
	if (button->configuration.graph.validate_context != NULL && !button->configuration.graph.validate_context(button->configuration.state_context)) {
		return fail(button, "Invalid state context before start", BUTTON_RESULT_INVALID_ARGUMENT);
	}
	button->processing = true;
	button_sample_t initial = {0};
	button_result_t result = button_input_start(&button->input, &initial);
	if (result == BUTTON_RESULT_OK) {
		button_state_context_t *context = button->configuration.state_context;
		context->input = initial;
		if (button->configuration.graph.reset_context != NULL) {
			button->configuration.graph.reset_context(context);
		}
		button->started = true;
		button->current_event_id = BUTTON_EVENT_ID_INVALID;
		button->pending_state_id = button->configuration.graph.start_state_id;
		button->pending_event_id = BUTTON_EVENT_ID_INVALID;
		button->has_pending_state = true;
		button->transitions_remaining = button->configuration.maximum_transitions_per_tick;
		result = settle_transitions(button);
		if (result == BUTTON_RESULT_OK) {
			log_message(&button->configuration, "Started");
		}
	} else {
		fail(button, "Input capture could not start", result);
	}
	button->processing = false;
	button->last_result = result;
	return result;
}

button_result_t button_state_machine_stop(button_state_machine_t *button) {
	const button_result_t access = access_result(button, false);
	if (access != BUTTON_RESULT_OK) {
		return access;
	}
	button->processing = true;
	const button_result_t result = button_input_stop(&button->input);
	if (result == BUTTON_RESULT_OK) {
		exit_current_state(button);
		button->started = false;
		button->current_state = NULL;
		button->current_event_id = BUTTON_EVENT_ID_INVALID;
		button->has_pending_state = false;
		log_message(&button->configuration, "Stopped");
	} else {
		fail(button, "Interrupt shutdown failed", result);
	}
	button->processing = false;
	button->last_result = result;
	return result;
}

button_result_t button_state_machine_deinit(button_state_machine_t *button) {
	const button_result_t result = button_state_machine_stop(button);
	if (result == BUTTON_RESULT_OK) {
		log_message(&button->configuration, "Deinitialized");
		*button = (button_state_machine_t){0};
	}
	return result;
}

static button_result_t on_input_sample(void *argument, button_sample_t sample) {
	button_state_machine_t *button = argument;
	button->configuration.state_context->input = sample;
	return dispatch_input(button);
}

button_result_t button_state_machine_tick(button_state_machine_t *button) {
	const button_result_t access = access_result(button, true);
	if (access != BUTTON_RESULT_OK) {
		return access;
	}
	button->processing = true;
	button->transitions_remaining = button->configuration.maximum_transitions_per_tick;
	const button_result_t result = button_input_process(&button->input, button->configuration.maximum_edges_per_tick, button, on_input_sample);
	if (result != BUTTON_RESULT_OK && button->started) {
		stop_after_error(button, "Input capture failed/overflowed; button stopped", result);
	}
	button->processing = false;
	button->last_result = result;
	return result;
}

static button_result_t schedule_state(button_state_machine_t *button, button_state_id_t state_id, button_event_id_t event_id) {
	if (!button_state_machine_is_started(button)) {
		return BUTTON_RESULT_INVALID_STATE;
	}
	if (button->notifying || (button->processing && !button->in_state_callback) || button->has_pending_state) {
		return BUTTON_RESULT_BUSY;
	}
	if (button_state_graph_find_state(&button->configuration.graph, state_id) == NULL) {
		return fail(button, "Requested state missing", BUTTON_RESULT_INVALID_ARGUMENT);
	}
	button->pending_state_id = state_id;
	button->pending_event_id = event_id;
	button->has_pending_state = true;
	if (button->processing) {
		return BUTTON_RESULT_OK;
	}
	button->processing = true;
	button->transitions_remaining = button->configuration.maximum_transitions_per_tick;
	const button_result_t result = settle_transitions(button);
	button->processing = false;
	button->last_result = result;
	return result;
}

button_result_t button_state_machine_set_state(button_state_machine_t *button, button_state_id_t state_id) { return schedule_state(button, state_id, BUTTON_EVENT_ID_INVALID); }

button_result_t button_state_machine_request_transition(button_state_machine_t *button, button_event_id_t event_id) {
	if (!button_state_machine_is_started(button)) {
		return BUTTON_RESULT_INVALID_STATE;
	}
	if (button->notifying || (button->processing && !button->in_state_callback)) {
		return BUTTON_RESULT_BUSY;
	}
	const button_state_graph_t *graph = &button->configuration.graph;
	for (size_t i = 0; i < graph->transition_count; ++i) {
		const button_state_transition_t *entry = &graph->transitions[i];
		if (entry->source_state_id == button->current_state->id && entry->event_id == event_id) {
			return schedule_state(button, entry->target_state_id, entry->notify_event ? event_id : BUTTON_EVENT_ID_INVALID);
		}
	}
	return fail(button, "Transition not found", BUTTON_RESULT_TRANSITION_NOT_FOUND);
}

button_result_t button_state_machine_emit_event(button_state_machine_t *button, button_event_id_t event_id) {
	if (!button_state_machine_is_started(button) || event_id == BUTTON_EVENT_ID_INVALID) {
		return BUTTON_RESULT_INVALID_ARGUMENT;
	}
	if (button->notifying || (button->processing && !button->in_state_callback)) {
		return BUTTON_RESULT_BUSY;
	}
	const bool was_processing = button->processing;
	button->processing = true;
	char message[80];
	snprintf(message, sizeof(message), "Event %u in %s", (unsigned int)event_id, button_state_machine_get_current_state_name(button));
	log_message(&button->configuration, message);
	notify_event(button, event_id);
	button->processing = was_processing;
	return BUTTON_RESULT_OK;
}

bool button_state_machine_is_started(const button_state_machine_t *button) { return button != NULL && button->initialized && button->started; }
bool button_state_machine_is_pressed(const button_state_machine_t *button) { return button_state_machine_is_started(button) && button->configuration.state_context->local_data.pressed; }
bool button_state_machine_is_raw_pressed(const button_state_machine_t *button) { return button_state_machine_is_started(button) && button->configuration.state_context->input.level == (button->configuration.state_context->pressed_level != 0U); }
button_state_id_t button_state_machine_get_current_state_id(const button_state_machine_t *button) { return button_state_machine_is_started(button) && button->current_state != NULL ? button->current_state->id : BUTTON_STATE_ID_INVALID; }
button_event_id_t button_state_machine_get_current_event_id(const button_state_machine_t *button) { return button_state_machine_is_started(button) ? button->current_event_id : BUTTON_EVENT_ID_INVALID; }
button_result_t button_state_machine_get_last_result(const button_state_machine_t *button) { return button != NULL ? button->last_result : BUTTON_RESULT_INVALID_ARGUMENT; }
uint32_t button_state_machine_get_milliseconds(const button_state_machine_t *button) { return button != NULL && button->configuration.state_context != NULL ? button->configuration.state_context->input.milliseconds : 0U; }
uint32_t button_state_machine_get_press_duration(const button_state_machine_t *button) { return button_state_machine_is_started(button) ? button_state_context_get_press_duration(button->configuration.state_context) : 0U; }
const char *button_state_machine_get_current_state_name(const button_state_machine_t *button) { return button_state_machine_is_started(button) && button->current_state != NULL && button->current_state->name != NULL ? button->current_state->name : "Stopped"; }
