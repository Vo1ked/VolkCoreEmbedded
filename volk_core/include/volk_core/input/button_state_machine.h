#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/input/button_state_types.h"
#include "volk_core/input/button_state_graph.h"
#include "volk_core/input/button_local_data.h"
#include "volk_core/input/button_edge_queue.h"
#include "volk_core/system/gpio_volk.h"
#include "volk_core/system/logger.h"
#include "volk_core/timing/time_counter.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum button_result_t { 
	BUTTON_RESULT_OK = 0, 
	BUTTON_RESULT_INVALID_ARGUMENT, 
	BUTTON_RESULT_NOT_INITIALIZED, 
	BUTTON_RESULT_INVALID_STATE, 
	BUTTON_RESULT_BUSY, 
	BUTTON_RESULT_IO_ERROR, 
	BUTTON_RESULT_TRANSITION_NOT_FOUND, 
	BUTTON_RESULT_EDGE_OVERFLOW, 
	BUTTON_RESULT_TRANSITION_LIMIT 
} button_result_t;

/* Reuse the library GPIO and clock contracts; the core has no platform headers. */
typedef struct button_adapter_t {
	gpio_adapter_t gpio;
	time_counter_t time_counter;
	void *interrupt_context;
	button_result_t (*start_interrupts)(void *context, gpio_pull_t pull, button_sample_t *initial);
	button_result_t (*stop_interrupts)(void *context);
	/* Pop the oldest edge, or return an atomic current sample with is_edge=false.
	 * ISR timestamps and the clock must use the same modulo-2^32 ms timebase. */
	button_result_t (*read_sample)(void *context, button_sample_t *sample, bool *is_edge);
} button_adapter_t;

typedef struct button_state_machine_t button_state_machine_t;
typedef void (*button_event_callback_t)(void *context, button_state_machine_t *button, button_event_id_t event_id);

typedef struct button_event_subscription_t {
	void *context;
	button_event_callback_t callback;
} button_event_subscription_t;

typedef struct button_state_machine_config_t {
	button_adapter_t adapter;
	gpio_pull_t pull_mode;
	uint32_t pressed_level;
	uint32_t debounce_milliseconds;
	uint32_t long_press_milliseconds;
	button_state_graph_t graph;
	void *state_context;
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

/* Zero-initialize before init. Own from one task/main loop, never from an ISR.
 * Adapter contexts and optional logger must outlive the button. No heap is used.
 * Fields are implementation state: use the API instead of modifying them. */
struct button_state_machine_t {
	const button_state_machine_methods_t *methods;
	button_state_machine_config_t configuration;
	gpio_t gpio;
	button_result_t last_result;
	button_state_id_t current_state_id;
	button_event_id_t current_event_id;
	uint32_t raw_changed_milliseconds;
	uint32_t pressed_since_milliseconds;
	uint32_t last_tick_milliseconds;
	button_local_data_t local_data;
	const button_state_t *current_state;
	button_state_id_t pending_state_id;
	button_event_id_t pending_event_id;
	size_t transitions_remaining;
	bool raw_pressed;
	bool pressed;
	bool initialized;
	bool started;
	bool processing;
	bool in_state_callback;
	bool notifying;
	bool has_pending_state;
	bool interrupts_started;
};

button_state_machine_config_t button_state_machine_default_configuration(button_adapter_t adapter);
button_result_t button_state_machine_init(button_state_machine_t *button, const button_state_machine_config_t *configuration);
button_result_t button_state_machine_deinit(button_state_machine_t *button);
button_result_t button_state_machine_start(button_state_machine_t *button);
button_result_t button_state_machine_stop(button_state_machine_t *button);
button_result_t button_state_machine_tick(button_state_machine_t *button);

/* enter/tick hooks may request one deferred transition. exit hooks and event
 * subscriptions are read-only. Lifecycle/reentrant tick always return BUSY. */
button_result_t button_state_machine_set_state(button_state_machine_t *button, button_state_id_t state_id);
button_result_t button_state_machine_request_transition(button_state_machine_t *button, button_event_id_t event_id);
button_result_t button_state_machine_emit_event(button_state_machine_t *button, button_event_id_t event_id);
bool button_state_machine_is_started(const button_state_machine_t *button);
bool button_state_machine_is_pressed(const button_state_machine_t *button);
button_state_id_t button_state_machine_get_current_state_id(const button_state_machine_t *button);
button_event_id_t button_state_machine_get_current_event_id(const button_state_machine_t *button);
const char *button_state_machine_get_current_state_name(const button_state_machine_t *button);
button_result_t button_state_machine_get_last_result(const button_state_machine_t *button);
uint32_t button_state_machine_get_milliseconds(const button_state_machine_t *button);
uint32_t button_state_machine_get_press_duration(const button_state_machine_t *button);
bool button_state_machine_is_raw_pressed(const button_state_machine_t *button);

#ifdef __cplusplus
}
#endif
