#include "volk_core/system/log_sender_stm.h"

#include <stdio.h>

#define LOG_MESSAGE_CAPACITY (LOG_SENDER_TAG_CAPACITY + LOG_SENDER_TEXT_CAPACITY + 20U)

static const char *message_type_to_string(log_message_type_t message_type) {
	switch (message_type) {
	case LOG_MESSAGE_TYPE_LOG:
		return "LOG";
	case LOG_MESSAGE_TYPE_WARNING:
		return "WARNING";
	case LOG_MESSAGE_TYPE_ERROR:
		return "ERROR";
	default:
		return "UNKNOWN";
	}
}

static void send_stm_log(void *context, log_message_type_t message_type, const char *tag, const char *text) {
	log_sender_stm_context_t *sender_context = (log_sender_stm_context_t *)(context);
	if (sender_context == NULL || sender_context->uart_handle == NULL) {
		return;
	}

	char message[LOG_MESSAGE_CAPACITY];
	const int character_count = snprintf(message, sizeof(message), "[%s][%s] %s\r\n", message_type_to_string(message_type), tag, text);
	if (character_count <= 0) {
		return;
	}

	const size_t message_length = (size_t)(character_count) < sizeof(message) ? (size_t)(character_count) : sizeof(message) - 1U;

	HAL_UART_Transmit(sender_context->uart_handle, (uint8_t *)(message), (uint16_t)(message_length), sender_context->timeout_milliseconds);
}

log_sender_t log_sender_stm_create_with_config(log_sender_stm_context_t *context,
	const log_sender_rtos_config_t *configuration) {
	if (context == NULL || context->uart_handle == NULL || context->timeout_milliseconds == HAL_MAX_DELAY ||
		!log_sender_rtos_init(&context->worker, (log_sender_t){.context = context, .send = send_stm_log}, configuration)) {
		return (log_sender_t){0};
	}
	return log_sender_rtos_create(&context->worker);
}

log_sender_t log_sender_stm_create(log_sender_stm_context_t *context) {
	log_sender_rtos_config_t configuration = log_sender_rtos_default_configuration();
	configuration.task_name = "log_stm";
	return log_sender_stm_create_with_config(context, &configuration);
}
