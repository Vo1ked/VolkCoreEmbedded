#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "volk_core/input/button_state_machine.h"
#include "volk_core/system/gpio_volk_esp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct button_esp_context_t {
	gpio_esp_context_t gpio;
	button_edge_queue_t edges;
	button_sample_t default_edges[32];
	portMUX_TYPE lock;
	TaskHandle_t wakeup_task;
	bool active;
	bool handler_added;
} button_esp_context_t;

/* Own this pin exclusively. Use a persistent hardware context in internal RAM.
 * The GPIO ISR service must use non-IRAM handlers (installation flags 0).
 * Configure an optional wakeup_task before start (notification index 0).
 * Replace edges.storage/capacity before start to use a larger static queue. */
button_adapter_t button_esp_create(button_esp_context_t *context, gpio_num_t pin);

#ifdef __cplusplus
}
#endif
