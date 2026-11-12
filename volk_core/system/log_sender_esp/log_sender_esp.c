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

log_sender_t log_sender_esp_create(void) { return (log_sender_t){.send = send_esp_log}; }
