#include "volk_core/input/button_state_machine.h"

#include <stddef.h>
#include <stdio.h>
#include "volk_core/input/default_button_config.h"

static const char *const log_tag = "button";
static const button_state_machine_methods_t methods = {
    .start = button_state_machine_start, .stop = button_state_machine_stop, .tick = button_state_machine_tick,
    .set_state = button_state_machine_set_state, .request_transition = button_state_machine_request_transition,
    .is_started = button_state_machine_is_started, .is_pressed = button_state_machine_is_pressed,
    .get_current_state_id = button_state_machine_get_current_state_id, .get_current_event_id = button_state_machine_get_current_event_id,
    .get_current_state_name = button_state_machine_get_current_state_name,
};

static void log_message(const button_state_machine_config_t *configuration, const char *text) {
    if (configuration->enable_logs && configuration->logger != NULL) {
        logger_log(configuration->logger, log_tag, text);
    }
}

static void log_failure(const button_state_machine_config_t *configuration, const char *text, button_result_t result) {
    if (configuration != NULL && configuration->enable_logs && configuration->logger != NULL) {
        char message[112];
        snprintf(message, sizeof(message), "%s (result: %d)", text, (int)result);
        logger_error(configuration->logger, log_tag, message);
    }
}

static button_result_t fail(button_state_machine_t *button, const char *text, button_result_t result) {
    button->last_result = result;
    log_failure(&button->configuration, text, result);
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

static const button_state_t *find_state(const button_state_graph_t *graph, button_state_id_t id) {
    for (size_t i = 0; i < graph->state_count; ++i) {
        if (graph->states[i] != NULL && graph->states[i]->id == id) {
            return graph->states[i];
        }
    }
    return NULL;
}

static bool valid_graph(const button_state_graph_t *graph) {
    if (graph->states == NULL || graph->state_count == 0U || graph->state_count > UINT16_MAX || (graph->transition_count > 0U && graph->transitions == NULL)) {
        return false;
    }
    for (size_t i = 0; i < graph->state_count; ++i) {
        if (graph->states[i] == NULL || graph->states[i]->id == BUTTON_STATE_ID_INVALID) {
            return false;
        }
        for (size_t j = 0; j < i; ++j) {
            if (graph->states[i]->id == graph->states[j]->id) {
                return false;
            }
        }
    }
    if (find_state(graph, graph->start_state_id) == NULL) {
        return false;
    }
    for (size_t i = 0; i < graph->transition_count; ++i) {
        const button_state_transition_t *entry = &graph->transitions[i];
        if (entry->event_id == BUTTON_EVENT_ID_INVALID || find_state(graph, entry->source_state_id) == NULL || find_state(graph, entry->target_state_id) == NULL) {
            return false;
        }
        for (size_t j = 0; j < i; ++j) {
            if (entry->source_state_id == graph->transitions[j].source_state_id && entry->event_id == graph->transitions[j].event_id) {
                return false;
            }
        }
    }
    return true;
}

static bool valid_configuration(const button_state_machine_config_t *configuration) {
    if (configuration == NULL || configuration->adapter.gpio.initialize == NULL || configuration->adapter.gpio.read == NULL || configuration->adapter.time_counter.get_milliseconds == NULL) {
        return false;
    }
    if (configuration->pressed_level > 1U || configuration->debounce_milliseconds == 0U || configuration->debounce_milliseconds > INT32_MAX || configuration->long_press_milliseconds <= configuration->debounce_milliseconds || configuration->long_press_milliseconds > INT32_MAX) {
        return false;
    }
    if (configuration->maximum_edges_per_tick == 0U || configuration->maximum_transitions_per_tick == 0U || !valid_graph(&configuration->graph)) {
        return false;
    }
    if (configuration->use_interrupts && (configuration->adapter.start_interrupts == NULL || configuration->adapter.stop_interrupts == NULL || configuration->adapter.read_sample == NULL)) {
        return false;
    }
    return configuration->pull_mode == GPIO_PULL_NONE || configuration->pull_mode == GPIO_PULL_UP || configuration->pull_mode == GPIO_PULL_DOWN;
}

static void notify_event(button_state_machine_t *button, button_event_id_t event_id) {
    button->current_event_id = event_id;
    char message[96];
    snprintf(message, sizeof(message), "Event %u in state %s", (unsigned int)event_id, button_state_machine_get_current_state_name(button));
    const bool was_notifying = button->notifying;
    button->notifying = true;
    log_message(&button->configuration, message);
    if (button->configuration.event_subscription.callback != NULL) {
        button->configuration.event_subscription.callback(button->configuration.event_subscription.context, button, event_id);
    }
    button->notifying = was_notifying;
}

static button_result_t stop_capture(button_state_machine_t *button) {
    if (!button->interrupts_started) {
        return BUTTON_RESULT_OK;
    }
    const button_result_t result = button->configuration.adapter.stop_interrupts(button->configuration.adapter.interrupt_context);
    if (result == BUTTON_RESULT_OK) {
        button->interrupts_started = false;
    }
    return result;
}

static button_result_t stop_after_error(button_state_machine_t *button, const char *text, button_result_t result) {
    const button_result_t stop_result = stop_capture(button);
    if (stop_result != BUTTON_RESULT_OK) {
        log_failure(&button->configuration, "Interrupt cleanup failed; call stop again", stop_result);
    }
    button->started = false;
    button->pressed = false;
    button->current_state = NULL;
    button->current_state_id = BUTTON_STATE_ID_INVALID;
    button->has_pending_state = false;
    return fail(button, text, result);
}

static button_result_t settle_transitions(button_state_machine_t *button) {
    while (button->has_pending_state) {
        if (button->transitions_remaining == 0U) {
            return stop_after_error(button, "State transition budget exhausted; button stopped", BUTTON_RESULT_TRANSITION_LIMIT);
        }
        --button->transitions_remaining;
        const button_state_t *target = find_state(&button->configuration.graph, button->pending_state_id);
        const button_event_id_t event_id = button->pending_event_id;
        button->has_pending_state = false;
        if (target == NULL) {
            return stop_after_error(button, "State no longer exists; graph must remain immutable", BUTTON_RESULT_INVALID_STATE);
        }
        if (event_id != BUTTON_EVENT_ID_INVALID) {
            notify_event(button, event_id);
        }
        /* exit hooks may clean up context but cannot schedule transitions. */
        if (button->current_state != NULL && button->current_state->exit != NULL) {
            button->current_state->exit(button, button->configuration.state_context);
        }
        button->current_state = target;
        button->current_state_id = target->id;
        button->in_state_callback = true;
        if (target->enter != NULL) {
            target->enter(button, button->configuration.state_context);
        }
        button->in_state_callback = false;
    }
    return BUTTON_RESULT_OK;
}

static button_result_t run_state(button_state_machine_t *button) {
    for (;;) {
        const size_t before = button->transitions_remaining;
        button->in_state_callback = true;
        if (button->current_state != NULL && button->current_state->tick != NULL) {
            button->current_state->tick(button, button->configuration.state_context, button->last_tick_milliseconds);
        }
        button->in_state_callback = false;
        const button_result_t result = settle_transitions(button);
        if (result != BUTTON_RESULT_OK || before == button->transitions_remaining) {
            return result;
        }
    }
}

static button_result_t poll_sample(button_state_machine_t *button, button_sample_t *sample) {
    if (!gpio_read(&button->gpio, &sample->level)) {
        return BUTTON_RESULT_IO_ERROR;
    }
    sample->milliseconds = (uint32_t)button->configuration.adapter.time_counter.get_milliseconds(button->configuration.adapter.time_counter.context);
    return BUTTON_RESULT_OK;
}

/* Replay debounce deadlines against ISR timestamps, not against task wake-up time. */
static button_result_t advance_to(button_state_machine_t *button, uint32_t now) {
    if ((uint32_t)(now - button->last_tick_milliseconds) > INT32_MAX) {
        return stop_after_error(button, "Out-of-order clock/sample; button stopped", BUTTON_RESULT_IO_ERROR);
    }
    if (button->raw_pressed != button->pressed && (uint32_t)(now - button->raw_changed_milliseconds) >= button->configuration.debounce_milliseconds) {
        button->last_tick_milliseconds = button->raw_changed_milliseconds + button->configuration.debounce_milliseconds;
        button->pressed = button->raw_pressed;
        if (button->pressed) {
            button->pressed_since_milliseconds = button->last_tick_milliseconds;
        }
        const button_result_t result = run_state(button);
        if (result != BUTTON_RESULT_OK) {
            return result;
        }
    }
    button->last_tick_milliseconds = now;
    return run_state(button);
}

button_state_machine_config_t button_state_machine_default_configuration(button_adapter_t adapter) {
    return (button_state_machine_config_t){.adapter = adapter, .pull_mode = GPIO_PULL_DOWN, .pressed_level = 1U, .debounce_milliseconds = 20U, .long_press_milliseconds = 2000U, .graph = default_button_config_create(), .maximum_edges_per_tick = 32U, .maximum_transitions_per_tick = 256U, .use_interrupts = true};
}

button_result_t button_state_machine_init(button_state_machine_t *button, const button_state_machine_config_t *configuration) {
    if (button == NULL || !valid_configuration(configuration)) {
        log_failure(configuration, "Invalid button configuration/graph", BUTTON_RESULT_INVALID_ARGUMENT);
        return BUTTON_RESULT_INVALID_ARGUMENT;
    }
    if (button->initialized || button->processing) {
        return BUTTON_RESULT_BUSY;
    }
    const button_state_machine_config_t copy = *configuration;
    gpio_t gpio = {0};
    const gpio_settings_t gpio_settings = {.adapter = copy.adapter.gpio, .direction = GPIO_DIRECTION_INPUT, .pull = copy.pull_mode};
    if (!gpio_init(&gpio, &gpio_settings)) {
        log_failure(&copy, "GPIO initialization failed", BUTTON_RESULT_IO_ERROR);
        return BUTTON_RESULT_IO_ERROR;
    }
    *button = (button_state_machine_t){.methods = &methods, .configuration = copy, .gpio = gpio, .initialized = true, .current_state_id = BUTTON_STATE_ID_INVALID, .current_event_id = BUTTON_EVENT_ID_INVALID};
    log_message(&button->configuration, "Initialized");
    return BUTTON_RESULT_OK;
}

button_result_t button_state_machine_start(button_state_machine_t *button) {
    const button_result_t access = access_result(button, false);
    if (access != BUTTON_RESULT_OK) {
        return access;
    }
    if (button->started || button->interrupts_started) {
        return BUTTON_RESULT_INVALID_STATE;
    }
    button_sample_t initial = {0};
    button_result_t result;
    if (button->configuration.use_interrupts) {
        result = button->configuration.adapter.start_interrupts(button->configuration.adapter.interrupt_context, button->configuration.pull_mode, &initial);
        button->interrupts_started = result == BUTTON_RESULT_OK;
    } else {
        result = poll_sample(button, &initial);
    }
    if (result != BUTTON_RESULT_OK) {
        return fail(button, "Input capture could not start", result);
    }
    button->processing = true;
    button->started = true;
    button->pressed = false;
    button->raw_pressed = initial.level == (button->configuration.pressed_level != 0U);
    button->raw_changed_milliseconds = initial.milliseconds;
    button->pressed_since_milliseconds = initial.milliseconds;
    button->last_tick_milliseconds = initial.milliseconds;
    button->current_event_id = BUTTON_EVENT_ID_INVALID;
    button->current_state = NULL;
    button->local_data = (button_local_data_t){0};
    button->transitions_remaining = button->configuration.maximum_transitions_per_tick;
    button->pending_state_id = button->configuration.graph.start_state_id;
    button->pending_event_id = BUTTON_EVENT_ID_INVALID;
    button->has_pending_state = true;
    result = settle_transitions(button);
    button->processing = false;
    button->last_result = result;
    if (result == BUTTON_RESULT_OK) {
        log_message(&button->configuration, "Started");
    }
    return result;
}

button_result_t button_state_machine_stop(button_state_machine_t *button) {
    const button_result_t access = access_result(button, false);
    if (access != BUTTON_RESULT_OK) {
        return access;
    }
    const button_result_t result = stop_capture(button);
    if (result != BUTTON_RESULT_OK) {
        return fail(button, "Interrupt shutdown failed", result);
    }
    button->processing = true;
    if (button->current_state != NULL && button->current_state->exit != NULL) {
        button->current_state->exit(button, button->configuration.state_context);
    }
    button->started = false;
    button->pressed = false;
    button->current_state = NULL;
    button->current_state_id = BUTTON_STATE_ID_INVALID;
    button->current_event_id = BUTTON_EVENT_ID_INVALID;
    button->has_pending_state = false;
    button->processing = false;
    button->last_result = BUTTON_RESULT_OK;
    log_message(&button->configuration, "Stopped");
    return BUTTON_RESULT_OK;
}

button_result_t button_state_machine_deinit(button_state_machine_t *button) {
    const button_result_t result = button_state_machine_stop(button);
    if (result != BUTTON_RESULT_OK) {
        return result;
    }
    log_message(&button->configuration, "Deinitialized");
    *button = (button_state_machine_t){0};
    return BUTTON_RESULT_OK;
}

button_result_t button_state_machine_tick(button_state_machine_t *button) {
    const button_result_t access = access_result(button, true);
    if (access != BUTTON_RESULT_OK) {
        return access;
    }
    button->processing = true;
    button->transitions_remaining = button->configuration.maximum_transitions_per_tick;
    button_result_t result = BUTTON_RESULT_OK;
    for (size_t i = 0; i < button->configuration.maximum_edges_per_tick; ++i) {
        button_sample_t sample = {0};
        bool is_edge = false;
        result = button->configuration.use_interrupts ? button->configuration.adapter.read_sample(button->configuration.adapter.interrupt_context, &sample, &is_edge) : poll_sample(button, &sample);
        if (result != BUTTON_RESULT_OK) {
            stop_after_error(button, "Input capture failed/overflowed; restart after recovery", result);
            break;
        }
        result = advance_to(button, sample.milliseconds);
        if (result != BUTTON_RESULT_OK) {
            break;
        }
        const bool pressed = sample.level == (button->configuration.pressed_level != 0U);
        if (is_edge || pressed != button->raw_pressed) {
            button->raw_pressed = pressed;
            button->raw_changed_milliseconds = sample.milliseconds;
        }
        if (!is_edge) {
            break;
        }
    }
    button->processing = false;
    button->last_result = result;
    return result;
}

static button_result_t schedule_state(button_state_machine_t *button, button_state_id_t state_id, button_event_id_t event_id) {
    if (button == NULL || !button->initialized || !button->started) {
        return BUTTON_RESULT_INVALID_STATE;
    }
    if (button->notifying || (button->processing && !button->in_state_callback) || button->has_pending_state) {
        return BUTTON_RESULT_BUSY;
    }
    if (find_state(&button->configuration.graph, state_id) == NULL) {
        return BUTTON_RESULT_INVALID_ARGUMENT;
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
        if (graph->transitions[i].source_state_id == button->current_state_id && graph->transitions[i].event_id == event_id) {
            return schedule_state(button, graph->transitions[i].target_state_id, event_id);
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
    notify_event(button, event_id);
    button->processing = was_processing;
    return BUTTON_RESULT_OK;
}

bool button_state_machine_is_started(const button_state_machine_t *button) { return button != NULL && button->initialized && button->started; }
bool button_state_machine_is_pressed(const button_state_machine_t *button) { return button_state_machine_is_started(button) && button->pressed; }
bool button_state_machine_is_raw_pressed(const button_state_machine_t *button) { return button_state_machine_is_started(button) && button->raw_pressed; }
button_state_id_t button_state_machine_get_current_state_id(const button_state_machine_t *button) { return button_state_machine_is_started(button) ? button->current_state_id : BUTTON_STATE_ID_INVALID; }
button_event_id_t button_state_machine_get_current_event_id(const button_state_machine_t *button) { return button_state_machine_is_started(button) ? button->current_event_id : BUTTON_EVENT_ID_INVALID; }
button_result_t button_state_machine_get_last_result(const button_state_machine_t *button) { return button != NULL ? button->last_result : BUTTON_RESULT_INVALID_ARGUMENT; }
uint32_t button_state_machine_get_milliseconds(const button_state_machine_t *button) { return button != NULL ? button->last_tick_milliseconds : 0U; }
uint32_t button_state_machine_get_press_duration(const button_state_machine_t *button) {
    if (!button_state_machine_is_started(button)) {
        return 0U;
    }
    const uint32_t end = button->raw_pressed ? button->last_tick_milliseconds : button->raw_changed_milliseconds;
    const uint32_t duration = end - button->pressed_since_milliseconds;
    return duration <= INT32_MAX ? duration : 0U;
}
const char *button_state_machine_get_current_state_name(const button_state_machine_t *button) {
    return button_state_machine_is_started(button) && button->current_state != NULL && button->current_state->name != NULL ? button->current_state->name : "Stopped";
}