#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct button_sample_t {
	uint32_t milliseconds;
	bool level;
} button_sample_t;

/* Caller supplies storage; platform adapters serialize all access with their lock.
 * No allocation, logging, user callbacks or HAL calls in these helpers. */
typedef struct button_edge_queue_t {
	button_sample_t *storage;
	size_t capacity;
	size_t head;
	size_t count;
	bool overflow;
} button_edge_queue_t;

#ifdef __cplusplus
extern "C" {
#endif
void button_edge_queue_reset(button_edge_queue_t *queue);
void button_edge_queue_push(button_edge_queue_t *queue, button_sample_t sample);
bool button_edge_queue_pop(button_edge_queue_t *queue, button_sample_t *sample);
#ifdef __cplusplus
}
#endif
