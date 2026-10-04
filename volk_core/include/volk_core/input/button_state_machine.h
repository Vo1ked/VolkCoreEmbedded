#pragma once

#include "volk_core/input/button_input.h"
#include "volk_core/input/button_state_graph.h"
#include "volk_core/system/logger.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct button_state_machine_t button_state_machine_t;
typedef void (*button_event_callback_t)(void *context, button_state_machine_t *button, button_event_id_t event_id);

typedef struct button_event_subscription_t {
	void *context;
	button_event_callback_t callback;
} button_event_subscription_t;

typedef struct button_state_machine_config_t {
	button_adapter_t adapter;
	gpio_pull_t pull_mode;
	button_state_graph_t graph;
	button_state_context_t *state_context;
	size_t maximum_edges_per_tick;
	size_t maximum_transitions_per_tick;
	button_event_subscription_t event_subscription;
	logger_t *logger;
	bool enable_logs;
	bool use_interrupts;
} button_state_machine_config_t;

typedef struct button_state_machine_methods_t {
	button_result_t (*start)(button_state_machine_t *button);
	button_result_t (*stop)(button_state_machine_t *button);
	button_result_t (*tick)(button_state_machine_t *button);
	button_result_t (*set_state)(button_state_machine_t *button, button_state_id_t state_id);
	button_result_t (*request_transition)(button_state_machine_t *button, button_event_id_t event_id);
	bool (*is_started)(const button_state_machine_t *button);
	bool (*is_pressed)(const button_state_machine_t *button);
	button_state_id_t (*get_current_state_id)(const button_state_machine_t *button);
	button_event_id_t (*get_current_event_id)(const button_state_machine_t *button);
	const char *(*get_current_state_name)(const button_state_machine_t *button);
} button_state_machine_methods_t;

/* Zero-initialize before init. One owning task/main loop, never an ISR.
 * Context, graph, adapter and logger must outlive the button. No heap is used.
 * Mutable press/gesture data belongs to state_context, not this dispatcher. */
struct button_state_machine_t {
	const button_state_machine_methods_t *methods;
	button_state_machine_config_t configuration;
	button_input_t input;
	const button_state_t *current_state;
	button_event_id_t current_event_id;
	button_state_id_t pending_state_id;
	button_event_id_t pending_event_id;
	button_result_t last_result;
	button_result_t callback_result;
	size_t transitions_remaining;
	bool initialized;
	bool started;
	bool processing;
	bool in_state_callback;
	bool notifying;
	bool has_pending_state;
};

button_state_machine_config_t button_state_machine_default_configuration(button_adapter_t adapter, button_state_context_t *state_context);
button_result_t button_state_machine_init(button_state_machine_t *button, const button_state_machine_config_t *configuration);
button_result_t button_state_machine_deinit(button_state_machine_t *button);
button_result_t button_state_machine_start(button_state_machine_t *button);
button_result_t button_state_machine_stop(button_state_machine_t *button);
button_result_t button_state_machine_tick(button_state_machine_t *button);

/* enter/tick may schedule one deferred transition. exit/event callbacks cannot
 * change the machine. Lifecycle and recursive tick return BUSY during dispatch. */
button_result_t button_state_machine_set_state(button_state_machine_t *button, button_state_id_t state_id);
button_result_t button_state_machine_request_transition(button_state_machine_t *button, button_event_id_t event_id);
button_result_t button_state_machine_emit_event(button_state_machine_t *button, button_event_id_t event_id);
bool button_state_machine_is_started(const button_state_machine_t *button);
bool button_state_machine_is_pressed(const button_state_machine_t *button);
bool button_state_machine_is_raw_pressed(const button_state_machine_t *button);
button_state_id_t button_state_machine_get_current_state_id(const button_state_machine_t *button);
button_event_id_t button_state_machine_get_current_event_id(const button_state_machine_t *button);
const char *button_state_machine_get_current_state_name(const button_state_machine_t *button);
button_result_t button_state_machine_get_last_result(const button_state_machine_t *button);
uint32_t button_state_machine_get_milliseconds(const button_state_machine_t *button);
uint32_t button_state_machine_get_press_duration(const button_state_machine_t *button);

#ifdef __cplusplus
}
#endif
