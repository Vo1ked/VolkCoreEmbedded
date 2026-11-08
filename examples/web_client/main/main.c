#include <stdio.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "volk_core/communication/web.h"
#include "volk_core/communication/web_esp.h"
#include "volk_core/system/log_sender_esp.h"

static web_t web;
static web_esp_context_t adapter_context;
static logger_t logger;
static uint8_t response_buffer[4096];
static unsigned completed;

static void on_complete(void *context, void *arg) {
	unsigned *count = context;
	const web_response_t *response = arg;
	printf("Request %u: %s, HTTP %d, %u bytes\n", *count + 1U,
		web_result_text(response->result), response->status_code, (unsigned)response->body_size);
	/* Use the explicit size: a response is not a NUL-terminated string. */
	if (response->body_size > 0U) {
		fwrite(response->body, 1, response->body_size, stdout);
		putchar('\n');
	}
	++*count;
}

void app_main(void) {
	if (CONFIG_VOLK_WEB_WIFI_SSID[0] == '\0') {
		ESP_LOGE("web_example", "Set Wi-Fi credentials in menuconfig -> VolkCore web example");
		return;
	}
	/* No automatic erase: report NVS initialization errors to the application. */
	ESP_ERROR_CHECK(nvs_flash_init());
	const logger_config_t logger_config = {.log_sender = log_sender_esp_create(), .enable_logs = true, .log_level = LOGGER_LOG_LEVEL_LOG};
	if (!logger_init(&logger, &logger_config) || !logger_add_log_tag(&logger, "web")) {
		return;
	}
	web_esp_config_t network = web_esp_default_configuration();
	network.connection_type = WEB_ESP_CONNECTION_WIFI_STA;
	network.wifi_ssid = CONFIG_VOLK_WEB_WIFI_SSID;
	network.wifi_password = CONFIG_VOLK_WEB_WIFI_PASSWORD;
	web_setup_t setup = web_default_configuration(web_esp_create(&adapter_context, &network));
	setup.rx_buffer = response_buffer;
	setup.rx_buffer_capacity = sizeof(response_buffer);
	setup.logger = &logger;
	setup.enable_logs = true;
	web_result_t result = web_init(&web, &setup);
	if (result != WEB_RESULT_OK) {
		ESP_LOGE("web_example", "web_init: %s", web_result_text(result));
		return;
	}
	const web_request_t get = {.url = CONFIG_VOLK_WEB_GET_URL, .callback_context = &completed, .on_complete = on_complete};
	result = web_get(&web, &get);
	while (result == WEB_RESULT_OK && web_is_busy(&web)) {
		(void)web_process(&web);
		vTaskDelay(pdMS_TO_TICKS(10));
	}
	if (result == WEB_RESULT_OK) {
		static const char body[] = "{\"source\":\"VolkCoreEmbedded\"}";
		static const web_header_t headers[] = {{"Content-Type", "application/json"}};
		const web_request_t post = {
			.url = CONFIG_VOLK_WEB_POST_URL, .headers = headers, .header_count = 1,
			.body = body, .body_size = sizeof(body) - 1U,
			.callback_context = &completed, .on_complete = on_complete,
		};
		result = web_post(&web, &post);
		while (result == WEB_RESULT_OK && web_is_busy(&web)) {
			(void)web_process(&web);
			vTaskDelay(pdMS_TO_TICKS(10));
		}
	}
	if (result != WEB_RESULT_OK) {
		ESP_LOGE("web_example", "Request rejected: %s", web_result_text(result));
	}
	result = web_deinit(&web);
	if (result != WEB_RESULT_OK) {
		ESP_LOGE("web_example", "web_deinit: %s", web_result_text(result));
	}
}
