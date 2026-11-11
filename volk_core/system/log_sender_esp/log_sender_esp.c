#include "volk_core/system/log_sender_esp.h"
#include <esp_log.h>

/* ESP-IDF may cache tag pointers beyond this call. Queue messages are reused,
 * so use a permanent transport tag and print the copied module tag as text. */
static const char *const esp_tag = "volk_core";

static void send_esp_log(void *context, log_message_type_t message_type, const char *tag, const char *text) {
	(void)context;

	switch (message_type) {
	case LOG_MESSAGE_TYPE_LOG:
		ESP_LOGI(esp_tag, "[%s] %s", tag, text);
		break;
	case LOG_MESSAGE_TYPE_WARNING:
		ESP_LOGW(esp_tag, "[%s] %s", tag, text);
		break;
	case LOG_MESSAGE_TYPE_ERROR:
		ESP_LOGE(esp_tag, "[%s] %s", tag, text);
		break;
	default:
		break;
	}
}

log_sender_t log_sender_esp_create_with_config(log_sender_rtos_t *context,
	const log_sender_rtos_config_t *configuration) {
	const log_sender_t output = {.send = send_esp_log};
	if (!log_sender_rtos_init(context, output, configuration)) {
		return (log_sender_t){0};
	}
	return log_sender_rtos_create(context);
}

log_sender_t log_sender_esp_create(void) {
	static log_sender_rtos_t sender;
	if (sender.queue == NULL) {
		log_sender_rtos_config_t configuration = log_sender_rtos_default_configuration();
		configuration.task_name = "log_esp";
		return log_sender_esp_create_with_config(&sender, &configuration);
	}
	return log_sender_rtos_create(&sender);
}
