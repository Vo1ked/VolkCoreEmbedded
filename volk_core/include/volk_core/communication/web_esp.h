#pragma once

#include "volk_core/communication/web.h"

#include "esp_event.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/queue.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum web_esp_connection_t {
	/* Application owns its Wi-Fi/Ethernet/PPP connection. Adapter only uses IP. */
	WEB_ESP_CONNECTION_EXISTING = 0,
	/* Adapter owns the Wi-Fi driver and a default STA interface exclusively. */
	WEB_ESP_CONNECTION_WIFI_STA
} web_esp_connection_t;

typedef struct web_esp_config_t {
	web_esp_connection_t connection_type;
	const char *wifi_ssid;
	const char *wifi_password; /* NULL or empty for an open network. */
	uint32_t connect_timeout_ms; /* Wi-Fi IPv4 wait, separate from HTTP I/O. */
	uint32_t task_stack_size; /* Bytes, not FreeRTOS words, on ESP-IDF. */
	const char *ca_cert_pem; /* Optional NUL-terminated trust root for HTTPS. */
	bool use_crt_bundle; /* Used when ca_cert_pem is NULL; requires sdkconfig. */
} web_esp_config_t;

/* Zero-initialize. Treat fields as private after create. All config pointees,
 * this context and the web_t must outlive web_deinit. Do not share the context.
 * Each accepted request creates a worker which deletes itself after publishing
 * completion. Only that worker touches the HTTP client; cancellation is
 * cooperative, never a forced task deletion or cross-task client close. */
typedef struct web_esp_context_t {
	web_esp_config_t config;
	QueueHandle_t completion_queue;
	EventGroupHandle_t events;
	esp_netif_t *netif;
	esp_event_handler_instance_t wifi_handler;
	esp_event_handler_instance_t ip_handler;
	web_request_t request;
	web_method_t method;
	uint8_t *rx_buffer;
	size_t rx_capacity;
	uint32_t timeout_ms;
	bool initialized;
	bool active;
	bool wifi_initialized;
	bool wifi_started;
} web_esp_context_t;

/* Existing network, 10-second Wi-Fi wait, 6144-byte worker stack, CA bundle. */
web_esp_config_t web_esp_default_configuration(void);
/* Create once before web_init; no SDK calls or resource allocation here.
 * Invalid pointers return an empty adapter. For reconfiguration deinit first. */
web_adapter_t web_esp_create(web_esp_context_t *context, const web_esp_config_t *config);

#ifdef __cplusplus
}
#endif
