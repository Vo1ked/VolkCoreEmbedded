#include "volk_core/system/log_sender_uart.h"
#include <stdio.h>

static const char *level_text(log_message_type_t type) {
	switch (type) {
	case LOG_MESSAGE_TYPE_LOG: return "LOG";
	case LOG_MESSAGE_TYPE_WARNING: return "WARNING";
	case LOG_MESSAGE_TYPE_ERROR: return "ERROR";
	default: return "UNKNOWN";
	}
}

static void transmit_message(void *context, log_message_type_t type, const char *tag, const char *text) {
	log_sender_uart_t *sender = context;
	const uart_adapter_t *adapter = &sender->configuration.adapter;
	/* Enough for the maximum copied tag/text, severity and framing. */
	char frame[LOG_SENDER_TAG_CAPACITY + LOG_SENDER_TEXT_CAPACITY + 20U];
	const int length = snprintf(frame, sizeof(frame), "[%s][%s] %s\r\n", level_text(type), tag, text);
	if (length <= 0 || (size_t)length >= sizeof(frame)) {
		return;
	}
	const TickType_t started = xTaskGetTickCount();
	bool transmitting = false;
	for (;;) {
		uart_result_t result;
		if (!transmitting) {
			result = adapter->transmit(adapter->context, (const uint8_t *)frame, (size_t)length);
			transmitting = result == UART_RESULT_OK;
		} else {
			bool complete = false;
			result = adapter->transmit_complete(adapter->context, &complete);
			if (result == UART_RESULT_OK && complete) {
				return;
			}
		}
		if ((result != UART_RESULT_OK && result != UART_RESULT_BUSY) ||
			(TickType_t)(xTaskGetTickCount() - started) >= sender->configuration.transmit_timeout) {
			/* Release any borrowed frame before its stack storage disappears. */
			adapter->abort_transmit(adapter->context);
			return;
		}
		vTaskDelay(1);
	}
}

log_sender_uart_config_t log_sender_uart_default_configuration(void) {
	log_sender_uart_config_t configuration = {
		.baud_rate = 115200U,
		.transmit_timeout = pdMS_TO_TICKS(1000),
		.task = log_sender_rtos_default_configuration()};
	configuration.task.task_name = "log_uart";
	if (configuration.transmit_timeout == 0) {
		configuration.transmit_timeout = 1;
	}
	return configuration;
}

log_sender_t log_sender_uart_create(log_sender_uart_t *sender,
	const log_sender_uart_config_t *configuration) {
	if (sender == NULL || sender->initialized || configuration == NULL ||
		configuration->baud_rate == 0U || configuration->transmit_timeout == 0 ||
		configuration->transmit_timeout > portMAX_DELAY / 2) {
		return (log_sender_t){0};
	}
	const uart_adapter_t *adapter = &configuration->adapter;
	if (adapter->initialize == NULL || adapter->shutdown == NULL || adapter->transmit == NULL ||
		adapter->transmit_complete == NULL || adapter->abort_transmit == NULL) {
		return (log_sender_t){0};
	}
	if (adapter->initialize(adapter->context, configuration->baud_rate) != UART_RESULT_OK) {
		return (log_sender_t){0};
	}
	sender->configuration = *configuration;
	sender->initialized = true;
	const log_sender_t output = {.context = sender, .send = transmit_message};
	if (!log_sender_rtos_init(&sender->worker, output, &configuration->task)) {
		/* If shutdown fails, keep initialized so the caller can retry deinit. */
		if (adapter->shutdown(adapter->context) == UART_RESULT_OK) {
			*sender = (log_sender_uart_t){0};
		}
		return (log_sender_t){0};
	}
	return log_sender_rtos_create(&sender->worker);
}

bool log_sender_uart_deinit(log_sender_uart_t *sender, TickType_t timeout) {
	if (sender == NULL) {
		return false;
	}
	if (!sender->initialized) {
		return true;
	}
	if (!log_sender_rtos_deinit(&sender->worker, timeout)) {
		return false;
	}
	const uart_adapter_t *adapter = &sender->configuration.adapter;
	adapter->abort_transmit(adapter->context);
	if (adapter->shutdown(adapter->context) != UART_RESULT_OK) {
		return false;
	}
	*sender = (log_sender_uart_t){0};
	return true;
}
