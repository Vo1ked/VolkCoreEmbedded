#include "volk_core/system/log_sender_rtos.h"
#include <stddef.h>

typedef struct queued_log_t {
	log_message_type_t type;
	bool stop;
	char tag[LOG_SENDER_TAG_CAPACITY];
	char text[LOG_SENDER_TEXT_CAPACITY];
} queued_log_t;

static void copy_string(char *destination, size_t capacity, const char *source) {
	size_t index = 0U;
	while (index + 1U < capacity && source[index] != '\0') {
		destination[index] = source[index];
		++index;
	}
	destination[index] = '\0';
}

static void sender_task(void *argument) {
	log_sender_rtos_t *sender = argument;
	queued_log_t message;
	for (;;) {
		if (xQueueReceive(sender->queue, &message, portMAX_DELAY) != pdTRUE) {
			continue;
		}
		if (message.stop) {
			/* No access to sender or its resources after publishing completion. */
			xSemaphoreGive(sender->stopped);
			vTaskDelete(NULL);
			return;
		}
		sender->output.send(sender->output.context, message.type, message.tag, message.text);
	}
}

log_sender_rtos_config_t log_sender_rtos_default_configuration(void) {
	return (log_sender_rtos_config_t){
		.task_name = "log_sender", .task_stack_size = 4096U,
		.task_priority = 1U, .queue_capacity = 16U};
}

bool log_sender_rtos_init(log_sender_rtos_t *sender, log_sender_t output,
						  const log_sender_rtos_config_t *configuration) {
	if (sender == NULL || sender->queue != NULL || output.send == NULL ||
		configuration == NULL || configuration->task_name == NULL ||
		configuration->task_name[0] == '\0' || configuration->task_stack_size == 0U ||
		configuration->queue_capacity == 0U || configuration->task_priority >= configMAX_PRIORITIES) {
		return false;
	}
#ifdef ESP_PLATFORM
	const uint32_t stack_depth = configuration->task_stack_size;
#else
	const uint32_t words = configuration->task_stack_size / sizeof(StackType_t) +
		(configuration->task_stack_size % sizeof(StackType_t) != 0U);
	const configSTACK_DEPTH_TYPE stack_depth = (configSTACK_DEPTH_TYPE)words;
	if ((uint32_t)stack_depth != words) {
		return false;
	}
#endif
	sender->queue = xQueueCreate(configuration->queue_capacity, sizeof(queued_log_t));
	if (sender->queue == NULL) {
		return false;
	}
	sender->stopped = xSemaphoreCreateBinary();
	if (sender->stopped == NULL) {
		vQueueDelete(sender->queue);
		*sender = (log_sender_rtos_t){0};
		return false;
	}
	sender->output = output;
	sender->stopping = false;
	if (xTaskCreate(sender_task, configuration->task_name, stack_depth, sender,
					configuration->task_priority, &sender->task) != pdPASS) {
		vSemaphoreDelete(sender->stopped);
		vQueueDelete(sender->queue);
		*sender = (log_sender_rtos_t){0};
		return false;
	}
	return true;
}

bool log_sender_rtos_try_send(log_sender_rtos_t *sender, log_message_type_t type,
							 const char *tag, const char *text) {
	if (sender == NULL || sender->queue == NULL || sender->stopping ||
		(type != LOG_MESSAGE_TYPE_LOG && type != LOG_MESSAGE_TYPE_WARNING && type != LOG_MESSAGE_TYPE_ERROR)) {
		return false;
	}
	queued_log_t message = {.type = type};
	copy_string(message.tag, sizeof(message.tag), tag == NULL ? "logger" : tag);
	copy_string(message.text, sizeof(message.text), text == NULL ? "" : text);
	return xQueueSend(sender->queue, &message, 0) == pdTRUE;
}

static void enqueue(void *context, log_message_type_t type, const char *tag, const char *text) {
	(void)log_sender_rtos_try_send(context, type, tag, text);
}

log_sender_t log_sender_rtos_create(log_sender_rtos_t *sender) {
	if (sender == NULL || sender->queue == NULL || sender->stopping) {
		return (log_sender_t){0};
	}
	return (log_sender_t){.context = sender, .send = enqueue};
}

bool log_sender_rtos_deinit(log_sender_rtos_t *sender, TickType_t timeout) {
	if (sender == NULL) {
		return false;
	}
	if (sender->queue == NULL) {
		return true;
	}
	if (!sender->stopping && xTaskGetCurrentTaskHandle() == sender->task) {
		return false;
	}
	const TickType_t started = xTaskGetTickCount();
	if (!sender->stopping) {
		const queued_log_t stop = {.stop = true};
		if (xQueueSend(sender->queue, &stop, timeout) != pdTRUE) {
			return false;
		}
		sender->stopping = true;
	}
	const TickType_t elapsed = xTaskGetTickCount() - started;
	const TickType_t remaining = timeout == portMAX_DELAY ? portMAX_DELAY :
		(elapsed < timeout ? timeout - elapsed : 0);
	if (xSemaphoreTake(sender->stopped, remaining) != pdTRUE) {
		return false;
	}
	vQueueDelete(sender->queue);
	vSemaphoreDelete(sender->stopped);
	*sender = (log_sender_rtos_t){0};
	return true;
}

TaskHandle_t log_sender_rtos_get_task(const log_sender_rtos_t *sender) {
	return sender != NULL && !sender->stopping ? sender->task : NULL;
}
