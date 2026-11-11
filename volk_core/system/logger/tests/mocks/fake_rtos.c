#include "fake_rtos.h"
#include "queue.h"
#include "semphr.h"
#include <assert.h>
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>

struct fake_queue_t {
	size_t capacity, item_size, count, head;
	unsigned char data[];
};

static jmp_buf dispatch;
static TaskHandle_t current_task;
static TickType_t tick_count;
static unsigned fail_after, waiting_sends;
static size_t allocations;

static void *allocate(size_t size) {
	if (fail_after != 0U && --fail_after == 0U) {
		return NULL;
	}
	void *result = calloc(1U, size);
	assert(result != NULL);
	++allocations;
	return result;
}

void fake_rtos_fail_allocation(unsigned nth_allocation) { fail_after = nth_allocation; }
size_t fake_rtos_live_allocations(void) { return allocations; }
unsigned fake_rtos_waiting_sends(void) { return waiting_sends; }

QueueHandle_t xQueueCreate(UBaseType_t capacity, UBaseType_t item_size) {
	QueueHandle_t queue = allocate(sizeof(*queue) + (size_t)capacity * item_size);
	if (queue != NULL) {
		queue->capacity = capacity;
		queue->item_size = item_size;
	}
	return queue;
}

BaseType_t xQueueSend(QueueHandle_t queue, const void *item, TickType_t timeout) {
	waiting_sends += timeout != 0U;
	if (queue->count == queue->capacity) {
		return pdFALSE;
	}
	const size_t tail = (queue->head + queue->count) % queue->capacity;
	memcpy(queue->data + tail * queue->item_size, item, queue->item_size);
	++queue->count;
	return pdTRUE;
}

BaseType_t xQueueReceive(QueueHandle_t queue, void *item, TickType_t timeout) {
	if (queue->count == 0U) {
		if (current_task != NULL && timeout != 0U) {
			longjmp(dispatch, 1);
		}
		return pdFALSE;
	}
	memcpy(item, queue->data + queue->head * queue->item_size, queue->item_size);
	queue->head = (queue->head + 1U) % queue->capacity;
	--queue->count;
	return pdTRUE;
}

void vQueueDelete(QueueHandle_t queue) {
	assert(queue != NULL);
	free(queue);
	--allocations;
}

SemaphoreHandle_t xSemaphoreCreateBinary(void) { return xQueueCreate(1U, 1U); }
BaseType_t xSemaphoreGive(SemaphoreHandle_t semaphore) {
	const unsigned char token = 1;
	return xQueueSend(semaphore, &token, 0);
}
BaseType_t xSemaphoreTake(SemaphoreHandle_t semaphore, TickType_t timeout) {
	(void)timeout;
	unsigned char token;
	return xQueueReceive(semaphore, &token, 0);
}

BaseType_t xTaskCreate(TaskFunction_t function, const char *name,
	configSTACK_DEPTH_TYPE depth, void *argument, UBaseType_t priority, TaskHandle_t *handle) {
	(void)name;
	*handle = allocate(sizeof(**handle));
	if (*handle == NULL) {
		return pdFALSE;
	}
	**handle = (struct fake_task_t){.function = function, .argument = argument,
		.priority = priority, .stack_depth = depth};
	return pdPASS;
}

void vTaskDelete(TaskHandle_t task) {
	assert(task == NULL && current_task != NULL); /* Only cooperative deletion. */
	free(current_task);
	--allocations;
	current_task = NULL;
	longjmp(dispatch, 1);
}
void vTaskDelay(TickType_t ticks) { assert(ticks > 0); tick_count += ticks; }
TickType_t xTaskGetTickCount(void) { return tick_count; }
TaskHandle_t xTaskGetCurrentTaskHandle(void) { return current_task; }

void fake_rtos_run(TaskHandle_t task) {
	assert(current_task == NULL && task != NULL);
	current_task = task;
	if (setjmp(dispatch) == 0) {
		task->function(task->argument);
	}
	current_task = NULL;
}
