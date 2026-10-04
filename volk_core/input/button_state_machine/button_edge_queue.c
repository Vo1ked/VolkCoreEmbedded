#include "volk_core/input/button_edge_queue.h"

void button_edge_queue_reset(button_edge_queue_t *queue) {
	queue->head = 0U;
	queue->count = 0U;
	queue->overflow = false;
}
void button_edge_queue_push(button_edge_queue_t *queue, button_sample_t sample) {
	if (queue->count == queue->capacity) {
		queue->overflow = true;
		return;
	}
	queue->storage[(queue->head + queue->count) % queue->capacity] = sample;
	++queue->count;
}
bool button_edge_queue_pop(button_edge_queue_t *queue, button_sample_t *sample) {
	if (queue->count == 0U) {
		return false;
	}
	*sample = queue->storage[queue->head];
	queue->head = (queue->head + 1U) % queue->capacity;
	--queue->count;
	return true;
}
