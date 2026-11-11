#pragma once

#include <stdbool.h>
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

#define LOG_SENDER_TAG_CAPACITY 64U
#define LOG_SENDER_TEXT_CAPACITY 256U

typedef struct log_sender_rtos_config_t {
	const char *task_name;
	uint32_t task_stack_size; /* Bytes on all platforms. */
	UBaseType_t task_priority;
	UBaseType_t queue_capacity;
} log_sender_rtos_config_t;

/* Zero-initialize; do not copy/move a live context. Fields are private.
 * Multiple producer tasks may send concurrently. Lifecycle operations require
 * exclusive access, with all producers stopped and the sender unregistered. */
typedef struct log_sender_rtos_t {
	log_sender_t output;
	QueueHandle_t queue;
	SemaphoreHandle_t stopped;
	TaskHandle_t task;
	bool stopping;
} log_sender_rtos_t;

/* Defaults: name "log_sender", 4096 bytes, priority 1, 16 queued messages. */
log_sender_rtos_config_t log_sender_rtos_default_configuration(void);
/* output.send runs only on the new worker; it must consume borrowed strings
 * before returning, and must eventually return for deinit to finish. */
bool log_sender_rtos_init(log_sender_rtos_t *sender, log_sender_t output,
						  const log_sender_rtos_config_t *configuration);
log_sender_t log_sender_rtos_create(log_sender_rtos_t *sender);
/* Task context only (not ISR). Copies strings, truncates to capacity - 1,
 * never waits for queue space or transport. False means dropped/not running. */
bool log_sender_rtos_try_send(log_sender_rtos_t *sender, log_message_type_t type,
							 const char *tag, const char *text);
/* Drain and stop cooperatively. May wait up to timeout ticks; false means retry
 * later and KEEP context/output alive. Never call from this sender's worker.
 * Does not force-delete a worker holding a transport lock. Idempotent. */
bool log_sender_rtos_deinit(log_sender_rtos_t *sender, TickType_t timeout);
/* Use with vTaskPrioritySet; valid until deinit begins. Do not delete the task. */
TaskHandle_t log_sender_rtos_get_task(const log_sender_rtos_t *sender);

#ifdef __cplusplus
}
#endif
