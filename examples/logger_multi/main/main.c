#include "volk_core/communication/uart_esp.h"
#include "volk_core/system/log_sender_esp.h"
#include "volk_core/system/log_sender_uart.h"
#include "volk_core/system/logger.h"
#include <stdio.h>

static logger_t logger;
static log_sender_uart_t uart_sender;
static uart_esp_context_t uart_hardware;

/* Only used on startup failure, before any producer starts logging. */
static void cleanup(void) {
	while (!logger_deinit(&logger, pdMS_TO_TICKS(100))) {
		vTaskDelay(1);
	}
	while (!log_sender_uart_deinit(&uart_sender)) {
		vTaskDelay(1);
	}
}

void app_main(void) {
	const log_sender_t console = log_sender_esp_create();
	logger_task_config_t task = logger_default_task_configuration();
	task.task_name = "log_outputs";
	task.queue_capacity = 32;

	log_sender_uart_config_t uart_config = log_sender_uart_default_configuration();
	uart_config.adapter = uart_esp_create(&uart_hardware, UART_NUM_1, 17, 18, 512U);
	const log_sender_t uart = log_sender_uart_create(&uart_sender, &uart_config);
	if (uart.send == NULL) {
		cleanup();
		return;
	}

	const log_sender_t senders[] = {console, uart};
	const logger_config_t configuration = {
		.log_senders = senders,
		.log_sender_count = sizeof(senders) / sizeof(senders[0]),
		.enable_logs = true,
		.log_level = LOGGER_LOG_LEVEL_LOG,
		.task = &task,
	};
	if (!logger_init(&logger, &configuration) || !logger_add_log_tag(&logger, "app")) {
		cleanup();
		return;
	}

	/* Runtime priority changes use the normal FreeRTOS task handle. */
	vTaskPrioritySet(logger_get_task(&logger), 3);
	for (unsigned counter = 0;; ++counter) {
		char message[64];
		snprintf(message, sizeof(message), "Counter: %u", counter);
		logger_log(&logger, "app", message);
		/* The local string has already been copied to the logger queue. */
		vTaskDelay(pdMS_TO_TICKS(1000));
	}
}
