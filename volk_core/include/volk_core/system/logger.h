#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "volk_core/system/log_sender.h"

#ifdef ESP_PLATFORM
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#else
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define LOGGER_MAXIMUM_LOG_TAGS_COUNT 16U
#define LOGGER_MAXIMUM_LOG_SENDERS_COUNT 4U
#define LOGGER_TAG_CAPACITY 64U
#define LOGGER_TEXT_CAPACITY 256U

typedef struct logger_task_config_t {
	const char *task_name;	  /* Borrowed; use a literal or keep alive with logger. */
	uint32_t task_stack_size; /* Bytes on ESP and standard FreeRTOS. */
	UBaseType_t task_priority;
	UBaseType_t queue_capacity;
} logger_task_config_t;

typedef enum logger_log_level_t { LOGGER_LOG_LEVEL_LOG = LOG_MESSAGE_TYPE_LOG, LOGGER_LOG_LEVEL_WARNING = LOG_MESSAGE_TYPE_WARNING, LOGGER_LOG_LEVEL_ERROR = LOG_MESSAGE_TYPE_ERROR, LOGGER_LOG_LEVEL_NONE } logger_log_level_t;

typedef struct logger_config_t {
	log_sender_t log_sender;
	bool enable_logs;
	/* Minimum severity; NONE suppresses all messages. */
	logger_log_level_t log_level;
	/* Optional additional senders, copied by init. Legacy log_sender is optional
	 * when this list is nonempty. The total number must fit the sender limit. */
	const log_sender_t *log_senders;
	size_t log_sender_count;
	/* NULL selects defaults. Copied by init; the pointer is not retained. */
	const logger_task_config_t *task;
} logger_config_t;

typedef struct logger_t logger_t;

struct logger_t {
	/* enable_logs and log_level may be changed between calls. */
	logger_config_t configuration;
	const char *log_tags[LOGGER_MAXIMUM_LOG_TAGS_COUNT];
	size_t log_tag_count;
	log_sender_t log_senders[LOGGER_MAXIMUM_LOG_SENDERS_COUNT];
	size_t log_sender_count;
	bool initialized;
	/* Private RTOS state, owned by this logger. */
	logger_task_config_t task_configuration;
	QueueHandle_t queue;
	SemaphoreHandle_t flushed;
	SemaphoreHandle_t stopped;
	TaskHandle_t task;
	bool flush_pending;
	bool stopping;
};

/* Zero-initialize the object. Successful init clears the allowed tags.
 * An empty tag list suppresses all messages. Init allocates a queue and worker.
 * Do not copy/move an initialized logger. Deinit before initializing again.
 * Multiple producer tasks may log concurrently with immutable configuration.
 * Serialize configuration/tag changes against producers. Sender changes also
 * require a successful flush with producers stopped. All APIs are task-only. */
bool logger_init(logger_t *logger, const logger_config_t *configuration);
/* Defaults: "logger", 4096 bytes, priority 1, 16 queued messages. */
logger_task_config_t logger_default_task_configuration(void);
/* Filters, copies strings and queues without waiting. False: invalid, filtered,
 * stopping, no senders or queue full. Strings truncate to capacity - 1 bytes. */
bool logger_try_log(logger_t *logger, log_message_type_t type, const char *tag, const char *text);
/* Wait for all callbacks preceding a FIFO barrier, including an active send.
 * timeout is a total budget in ticks; zero polls, portMAX_DELAY waits forever.
 * False: retry to finish the SAME pending barrier (newer logs are not covered).
 * Serialize flush/deinit; never call them from this logger's worker.
 * For sleep, quiesce producers until wake-up; finish any older pending barrier
 * then start a fresh flush so it covers all messages accepted before quiescing.
 * Success confirms callback completion, not physical TX or delivery. */
bool logger_flush(logger_t *logger, TickType_t timeout);
/* Stop producers first. Drains and cooperatively stops the worker; never
 * force-deletes it. False: retry, keeping logger and senders alive. Idempotent.
 * Senders/ports remain caller-owned and can be destroyed after success. */
bool logger_deinit(logger_t *logger, TickType_t timeout);
/* For vTaskPrioritySet only; do not suspend/delete the worker externally. */
TaskHandle_t logger_get_task(const logger_t *logger);
/* Identity is (send, context). Duplicate additions succeed without duplication.
 * Registration does not own/start/stop a sender; remove before destroying it.
 * Stop producers and flush before changing registrations after logging. */
bool logger_add_log_sender(logger_t *logger, log_sender_t sender);
bool logger_remove_log_sender(logger_t *logger, log_sender_t sender);
/* Tags are compared by string content (case-sensitive), not pointer identity.
 * The registered string is borrowed: keep it alive and unchanged until removed
 * or reinitialized. NULL/empty tags are rejected. Adding a duplicate succeeds;
 * adding to a full list or removing an absent tag returns false. */
bool logger_add_log_tag(logger_t *logger, const char *tag);
bool logger_remove_log_tag(logger_t *logger, const char *tag);
/* NULL message tags use "logger" (which must be allowed); NULL text uses "". */
void logger_log(logger_t *logger, const char *tag, const char *text);
void logger_warning(logger_t *logger, const char *tag, const char *text);
void logger_error(logger_t *logger, const char *tag, const char *text);

#ifdef __cplusplus
}
#endif
