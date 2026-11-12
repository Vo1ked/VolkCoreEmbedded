#include "volk_core/system/logger.h"
#include <string.h>

static const char *const default_log_tag = "logger";

typedef enum queued_log_kind_t { QUEUED_LOG_MESSAGE, QUEUED_LOG_FLUSH, QUEUED_LOG_STOP } queued_log_kind_t;

typedef struct queued_log_t {
	queued_log_kind_t kind;
	log_message_type_t type;
	char tag[LOGGER_TAG_CAPACITY];
	char text[LOGGER_TEXT_CAPACITY];
} queued_log_t;

static void copy_string(char *destination, size_t capacity, const char *source) {
	size_t index = 0U;
	while (index + 1U < capacity && source[index] != '\0') {
		destination[index] = source[index];
		++index;
	}
	destination[index] = '\0';
}

static void logger_task(void *argument) {
	logger_t *logger = argument;
	queued_log_t message;
	for (;;) {
		if (xQueueReceive(logger->queue, &message, portMAX_DELAY) != pdTRUE) {
			continue;
		}
		if (message.kind == QUEUED_LOG_STOP) {
			/* Do not access logger/resources after publishing completion. */
			xSemaphoreGive(logger->stopped);
			vTaskDelete(NULL);
			return;
		}
		if (message.kind == QUEUED_LOG_FLUSH) {
			xSemaphoreGive(logger->flushed);
			continue;
		}
		for (size_t index = 0; index < logger->log_sender_count; ++index) {
			const log_sender_t sender = logger->log_senders[index];
			sender.send(sender.context, message.type, message.tag, message.text);
		}
	}
}

logger_task_config_t logger_default_task_configuration(void) { return (logger_task_config_t){.task_name = "logger", .task_stack_size = 4096U, .task_priority = 1U, .queue_capacity = 16U}; }

static void release_resources(logger_t *logger) {
	if (logger->queue != NULL) {
		vQueueDelete(logger->queue);
	}
	if (logger->flushed != NULL) {
		vSemaphoreDelete(logger->flushed);
	}
	if (logger->stopped != NULL) {
		vSemaphoreDelete(logger->stopped);
	}
	*logger = (logger_t){0};
}

static bool start_worker(logger_t *logger) {
	const logger_task_config_t *config = &logger->task_configuration;
#ifdef ESP_PLATFORM
	const uint32_t stack_depth = config->task_stack_size;
#else
	const uint32_t words = config->task_stack_size / sizeof(StackType_t) + (config->task_stack_size % sizeof(StackType_t) != 0U);
	const configSTACK_DEPTH_TYPE stack_depth = (configSTACK_DEPTH_TYPE)words;
	if ((uint32_t)stack_depth != words) {
		return false;
	}
#endif
	logger->queue = xQueueCreate(config->queue_capacity, sizeof(queued_log_t));
	if (logger->queue == NULL) {
		return false;
	}
	logger->flushed = xSemaphoreCreateBinary();
	if (logger->flushed == NULL) {
		return false;
	}
	logger->stopped = xSemaphoreCreateBinary();
	if (logger->stopped == NULL) {
		return false;
	}
	return xTaskCreate(logger_task, config->task_name, stack_depth, logger, config->task_priority, &logger->task) == pdPASS;
}

static bool is_valid_log_level(logger_log_level_t level) { return level == LOGGER_LOG_LEVEL_LOG || level == LOGGER_LOG_LEVEL_WARNING || level == LOGGER_LOG_LEVEL_ERROR || level == LOGGER_LOG_LEVEL_NONE; }

static size_t find_log_tag(const logger_t *logger, const char *tag) {
	for (size_t index = 0; index < logger->log_tag_count; ++index) {
		if (strcmp(logger->log_tags[index], tag) == 0) {
			return index;
		}
	}
	return logger->log_tag_count;
}

bool logger_try_log(logger_t *logger, log_message_type_t message_type, const char *tag, const char *text) {
	if (logger == NULL || !logger->initialized || logger->stopping || !logger->configuration.enable_logs || logger->log_sender_count == 0U || (message_type != LOG_MESSAGE_TYPE_LOG && message_type != LOG_MESSAGE_TYPE_WARNING && message_type != LOG_MESSAGE_TYPE_ERROR)) {
		return false;
	}

	const logger_log_level_t level = logger->configuration.log_level;
	if (!is_valid_log_level(level) || level == LOGGER_LOG_LEVEL_NONE || (int)message_type < (int)level) {
		return false;
	}

	const char *effective_tag = tag == NULL ? default_log_tag : tag;
	if (find_log_tag(logger, effective_tag) == logger->log_tag_count) {
		return false;
	}

	queued_log_t message = {.kind = QUEUED_LOG_MESSAGE, .type = message_type};
	copy_string(message.tag, sizeof(message.tag), effective_tag);
	copy_string(message.text, sizeof(message.text), text == NULL ? "" : text);
	return xQueueSend(logger->queue, &message, 0) == pdTRUE;
}

bool logger_init(logger_t *logger, const logger_config_t *configuration) {
	if (logger == NULL || configuration == NULL || logger->initialized || !is_valid_log_level(configuration->log_level) || configuration->log_sender_count > LOGGER_MAXIMUM_LOG_SENDERS_COUNT || (configuration->log_sender_count != 0U && configuration->log_senders == NULL)) {
		return false;
	}
	const logger_task_config_t task = configuration->task == NULL ? logger_default_task_configuration() : *configuration->task;
	if (task.task_name == NULL || task.task_name[0] == '\0' || task.task_stack_size == 0U || task.queue_capacity == 0U || task.task_priority >= configMAX_PRIORITIES) {
		return false;
	}
	/* Validate sender descriptors before allocating resources. */
	logger_t next = {.configuration = *configuration, .initialized = true};
	next.task_configuration = task;
	if (configuration->log_sender.send != NULL) {
		logger_add_log_sender(&next, configuration->log_sender);
	}
	for (size_t index = 0; index < configuration->log_sender_count; ++index) {
		if (!logger_add_log_sender(&next, configuration->log_senders[index])) {
			return false;
		}
	}
	if (next.log_sender_count == 0U) {
		return false;
	}
	*logger = next;
	/* Retain a self-contained snapshot, never the caller's temporary array. */
	logger->configuration.log_sender = (log_sender_t){0};
	logger->configuration.log_senders = logger->log_senders;
	logger->configuration.log_sender_count = logger->log_sender_count;
	logger->configuration.task = &logger->task_configuration;
	if (!start_worker(logger)) {
		release_resources(logger);
		return false;
	}
	return true;
}

static TickType_t remaining_timeout(TickType_t started, TickType_t timeout) {
	const TickType_t elapsed = xTaskGetTickCount() - started;
	return timeout == portMAX_DELAY ? portMAX_DELAY : (elapsed < timeout ? timeout - elapsed : 0);
}

bool logger_flush(logger_t *logger, TickType_t timeout) {
	if (logger == NULL || !logger->initialized || logger->stopping || xTaskGetCurrentTaskHandle() == logger->task) {
		return false;
	}
	const TickType_t started = xTaskGetTickCount();
	if (!logger->flush_pending) {
		const queued_log_t barrier = {.kind = QUEUED_LOG_FLUSH};
		if (xQueueSend(logger->queue, &barrier, timeout) != pdTRUE) {
			return false;
		}
		logger->flush_pending = true;
	}
	if (xSemaphoreTake(logger->flushed, remaining_timeout(started, timeout)) != pdTRUE) {
		return false;
	}
	logger->flush_pending = false;
	return true;
}

bool logger_deinit(logger_t *logger, TickType_t timeout) {
	if (logger == NULL) {
		return false;
	}
	if (!logger->initialized) {
		return true;
	}
	if (xTaskGetCurrentTaskHandle() == logger->task) {
		return false;
	}
	const TickType_t started = xTaskGetTickCount();
	if (!logger->stopping) {
		const queued_log_t stop = {.kind = QUEUED_LOG_STOP};
		if (xQueueSend(logger->queue, &stop, timeout) != pdTRUE) {
			return false;
		}
		logger->stopping = true;
	}
	if (xSemaphoreTake(logger->stopped, remaining_timeout(started, timeout)) != pdTRUE) {
		return false;
	}
	release_resources(logger);
	return true;
}

TaskHandle_t logger_get_task(const logger_t *logger) { return logger != NULL && logger->initialized && !logger->stopping ? logger->task : NULL; }

static size_t find_log_sender(const logger_t *logger, log_sender_t sender) {
	for (size_t index = 0; index < logger->log_sender_count; ++index) {
		if (logger->log_senders[index].send == sender.send && logger->log_senders[index].context == sender.context) {
			return index;
		}
	}
	return logger->log_sender_count;
}

bool logger_add_log_sender(logger_t *logger, log_sender_t sender) {
	if (logger == NULL || !logger->initialized || sender.send == NULL) {
		return false;
	}
	if (find_log_sender(logger, sender) < logger->log_sender_count) {
		return true;
	}
	if (logger->log_sender_count == LOGGER_MAXIMUM_LOG_SENDERS_COUNT) {
		return false;
	}
	logger->log_senders[logger->log_sender_count++] = sender;
	logger->configuration.log_sender_count = logger->log_sender_count;
	return true;
}

bool logger_remove_log_sender(logger_t *logger, log_sender_t sender) {
	if (logger == NULL || !logger->initialized || sender.send == NULL) {
		return false;
	}
	const size_t index = find_log_sender(logger, sender);
	if (index == logger->log_sender_count) {
		return false;
	}
	for (size_t next = index + 1U; next < logger->log_sender_count; ++next) {
		logger->log_senders[next - 1U] = logger->log_senders[next];
	}
	logger->log_senders[--logger->log_sender_count] = (log_sender_t){0};
	logger->configuration.log_sender_count = logger->log_sender_count;
	return true;
}

bool logger_add_log_tag(logger_t *logger, const char *tag) {
	if (logger == NULL || !logger->initialized || tag == NULL || tag[0] == '\0') {
		return false;
	}
	if (find_log_tag(logger, tag) < logger->log_tag_count) {
		return true;
	}
	if (logger->log_tag_count == LOGGER_MAXIMUM_LOG_TAGS_COUNT) {
		return false;
	}
	logger->log_tags[logger->log_tag_count++] = tag;
	return true;
}

bool logger_remove_log_tag(logger_t *logger, const char *tag) {
	if (logger == NULL || !logger->initialized || tag == NULL || tag[0] == '\0') {
		return false;
	}
	const size_t index = find_log_tag(logger, tag);
	if (index == logger->log_tag_count) {
		return false;
	}
	for (size_t next = index + 1U; next < logger->log_tag_count; ++next) {
		logger->log_tags[next - 1U] = logger->log_tags[next];
	}
	logger->log_tags[--logger->log_tag_count] = NULL;
	return true;
}

void logger_log(logger_t *logger, const char *tag, const char *text) { (void)logger_try_log(logger, LOG_MESSAGE_TYPE_LOG, tag, text); }

void logger_warning(logger_t *logger, const char *tag, const char *text) { (void)logger_try_log(logger, LOG_MESSAGE_TYPE_WARNING, tag, text); }

void logger_error(logger_t *logger, const char *tag, const char *text) { (void)logger_try_log(logger, LOG_MESSAGE_TYPE_ERROR, tag, text); }
