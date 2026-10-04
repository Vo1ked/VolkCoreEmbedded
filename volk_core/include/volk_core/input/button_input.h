#pragma once

#include "volk_core/input/button_edge_queue.h"
#include "volk_core/input/button_result.h"
#include "volk_core/system/gpio_volk.h"
#include "volk_core/timing/time_counter.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct button_adapter_t {
	gpio_adapter_t gpio;
	time_counter_t time_counter;
	void *interrupt_context;
	button_result_t (*start_interrupts)(void *context, gpio_pull_t pull, button_sample_t *initial);
	button_result_t (*stop_interrupts)(void *context);
	/* Pop an edge or take an atomic current sample with is_edge=false. */
	button_result_t (*read_sample)(void *context, button_sample_t *sample, bool *is_edge);
} button_adapter_t;

/* Input transport only: no debounce, gestures, state transitions or logging. */
typedef struct button_input_t {
	button_adapter_t adapter;
	gpio_t gpio;
	gpio_pull_t pull;
	uint32_t last_sample_milliseconds;
	button_sample_t last_sample;
	bool use_interrupts;
	bool interrupts_started;
} button_input_t;

button_result_t button_input_init(button_input_t *input, button_adapter_t adapter, gpio_pull_t pull, bool use_interrupts);
button_result_t button_input_start(button_input_t *input, button_sample_t *initial);
button_result_t button_input_stop(button_input_t *input);
button_result_t button_input_read(button_input_t *input, button_sample_t *sample, bool *is_edge);
button_result_t button_input_process(button_input_t *input, size_t maximum_samples, void *context, button_result_t (*on_sample)(void *context, button_sample_t sample));

#ifdef __cplusplus
}
#endif
