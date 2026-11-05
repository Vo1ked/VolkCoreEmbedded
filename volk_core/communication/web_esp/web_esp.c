#include "volk_core/communication/web_esp.h"

#include <errno.h>
#include <limits.h>
#include <string.h>

#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "esp_wifi_default.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#define WEB_ESP_CONNECTED BIT0
#define WEB_ESP_CANCEL BIT1
#define WEB_ESP_STOPPING BIT2

static web_result_t from_esp(esp_err_t error) {
	switch (error) {
	case ESP_OK: return WEB_RESULT_OK;
	case ESP_ERR_NO_MEM: return WEB_RESULT_NO_MEMORY;
	case ESP_ERR_INVALID_ARG: return WEB_RESULT_INVALID_ARGUMENT;
	case ESP_ERR_NOT_SUPPORTED: return WEB_RESULT_NOT_SUPPORTED;
	case ESP_ERR_TIMEOUT:
	case ESP_ERR_HTTP_CONNECTING: return WEB_RESULT_TIMEOUT;
	case ESP_ERR_HTTP_CONNECT: return WEB_RESULT_CONNECTION_ERROR;
	default: return WEB_RESULT_IO_ERROR;
	}
}

static bool cancelled(web_esp_context_t *context) {
	return (xEventGroupGetBits(context->events) & WEB_ESP_CANCEL) != 0;
}

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
	web_esp_context_t *context = arg;
	if ((xEventGroupGetBits(context->events) & WEB_ESP_STOPPING) != 0) {
		return;
	}
	if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
		xEventGroupClearBits(context->events, WEB_ESP_CONNECTED);
		/* Connection failures are bounded by the worker's connect timeout. */
		(void)esp_wifi_connect();
	} else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
		const ip_event_got_ip_t *event = data;
		if (event->esp_netif == context->netif) {
			xEventGroupSetBits(context->events, WEB_ESP_CONNECTED);
		}
	} else if (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP) {
		xEventGroupClearBits(context->events, WEB_ESP_CONNECTED);
	}
}

/* Idempotent teardown, also used for initialization rollback. Shared TCP/IP
 * and the default event loop are intentionally not destroyed. */
static web_result_t release_resources(web_esp_context_t *context) {
	if (context->events != NULL) {
		xEventGroupSetBits(context->events, WEB_ESP_STOPPING);
	}
	if (context->wifi_started) {
		const esp_err_t error = esp_wifi_stop();
		if (error != ESP_OK && error != ESP_ERR_WIFI_NOT_STARTED) {
			return from_esp(error);
		}
		context->wifi_started = false;
	}
	if (context->wifi_handler != NULL) {
		const esp_err_t error = esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, context->wifi_handler);
		if (error != ESP_OK) {
			return from_esp(error);
		}
		context->wifi_handler = NULL;
	}
	if (context->ip_handler != NULL) {
		const esp_err_t error = esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID, context->ip_handler);
		if (error != ESP_OK) {
			return from_esp(error);
		}
		context->ip_handler = NULL;
	}
	if (context->wifi_initialized) {
		const esp_err_t error = esp_wifi_deinit();
		if (error != ESP_OK) {
			return from_esp(error);
		}
		context->wifi_initialized = false;
	}
	if (context->netif != NULL) {
		esp_netif_destroy_default_wifi(context->netif);
		context->netif = NULL;
	}
	if (context->events != NULL) {
		vEventGroupDelete(context->events);
		context->events = NULL;
	}
	if (context->completion_queue != NULL) {
		vQueueDelete(context->completion_queue);
		context->completion_queue = NULL;
	}
	return WEB_RESULT_OK;
}

static web_result_t initialize_wifi(web_esp_context_t *context) {
	/* Refuse to take over another module's global Wi-Fi driver/default STA. */
	wifi_mode_t mode;
	if (esp_wifi_get_mode(&mode) != ESP_ERR_WIFI_NOT_INIT || esp_netif_get_handle_from_ifkey("WIFI_STA_DEF") != NULL) {
		return WEB_RESULT_BUSY;
	}
	esp_err_t error = esp_netif_init();
	if (error != ESP_OK) {
		return from_esp(error);
	}
	error = esp_event_loop_create_default();
	if (error != ESP_OK && error != ESP_ERR_INVALID_STATE) {
		return from_esp(error);
	}
	wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
	error = esp_wifi_init(&init);
	if (error != ESP_OK) {
		return from_esp(error);
	}
	context->wifi_initialized = true;
	/* The convenience create_default_wifi_sta uses abort-on-error internally.
	 * Use its public steps so allocation/attachment failures can be returned. */
	esp_netif_config_t netif_config = ESP_NETIF_DEFAULT_WIFI_STA();
	context->netif = esp_netif_new(&netif_config);
	if (context->netif == NULL) {
		return WEB_RESULT_NO_MEMORY;
	}
	error = esp_netif_attach_wifi_station(context->netif);
	if (error == ESP_OK) {
		error = esp_wifi_set_default_wifi_sta_handlers();
	}
	if (error == ESP_OK) {
		error = esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, context, &context->wifi_handler);
	}
	if (error == ESP_OK) {
		error = esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID, wifi_event, context, &context->ip_handler);
	}
	if (error == ESP_OK) {
		error = esp_wifi_set_storage(WIFI_STORAGE_RAM);
	}
	if (error == ESP_OK) {
		error = esp_wifi_set_mode(WIFI_MODE_STA);
	}
	wifi_config_t wifi = {0};
	memcpy(wifi.sta.ssid, context->config.wifi_ssid, strlen(context->config.wifi_ssid));
	if (context->config.wifi_password != NULL) {
		memcpy(wifi.sta.password, context->config.wifi_password, strlen(context->config.wifi_password));
	}
	if (error == ESP_OK) {
		error = esp_wifi_set_config(WIFI_IF_STA, &wifi);
	}
	if (error == ESP_OK) {
		error = esp_wifi_start();
		context->wifi_started = error == ESP_OK;
	}
	return from_esp(error);
}

static web_result_t initialize(void *arg) {
	web_esp_context_t *context = arg;
	if (context == NULL) {
		return WEB_RESULT_INVALID_ARGUMENT;
	}
	if (context->initialized || context->events != NULL || context->completion_queue != NULL) {
		return WEB_RESULT_BUSY;
	}
	const web_esp_config_t *config = &context->config;
	if ((config->connection_type != WEB_ESP_CONNECTION_EXISTING && config->connection_type != WEB_ESP_CONNECTION_WIFI_STA) ||
		config->task_stack_size < 4096U || config->connect_timeout_ms == 0U || config->connect_timeout_ms > INT_MAX) {
		return WEB_RESULT_INVALID_ARGUMENT;
	}
	if (config->connection_type == WEB_ESP_CONNECTION_WIFI_STA &&
		(config->wifi_ssid == NULL || strlen(config->wifi_ssid) == 0U || strlen(config->wifi_ssid) > 32U ||
		(config->wifi_password != NULL && strlen(config->wifi_password) > 64U))) {
		return WEB_RESULT_INVALID_ARGUMENT;
	}
	context->completion_queue = xQueueCreate(1, sizeof(web_response_t));
	context->events = xEventGroupCreate();
	web_result_t result = context->completion_queue == NULL || context->events == NULL ? WEB_RESULT_NO_MEMORY : WEB_RESULT_OK;
	if (result == WEB_RESULT_OK && config->connection_type == WEB_ESP_CONNECTION_WIFI_STA) {
		result = initialize_wifi(context);
	}
	if (result != WEB_RESULT_OK) {
		(void)release_resources(context);
		return result;
	}
	context->initialized = true;
	return WEB_RESULT_OK;
}

static web_result_t shutdown(void *arg) {
	web_esp_context_t *context = arg;
	if (context == NULL || !context->initialized) {
		return WEB_RESULT_NOT_INITIALIZED;
	}
	if (context->active) {
		return WEB_RESULT_BUSY;
	}
	const web_result_t result = release_resources(context);
	if (result == WEB_RESULT_OK) {
		context->initialized = false;
	}
	return result;
}

static web_result_t wait_for_connection(web_esp_context_t *context) {
	if (context->config.connection_type == WEB_ESP_CONNECTION_EXISTING) {
		return cancelled(context) ? WEB_RESULT_CANCELLED : WEB_RESULT_OK;
	}
	const uint64_t requested_ticks = ((uint64_t)context->config.connect_timeout_ms * configTICK_RATE_HZ + 999U) / 1000U;
	const TickType_t ticks = requested_ticks >= portMAX_DELAY ? portMAX_DELAY - 1U : (TickType_t)requested_ticks;
	const EventBits_t bits = xEventGroupWaitBits(context->events, WEB_ESP_CONNECTED | WEB_ESP_CANCEL, pdFALSE, pdFALSE, ticks);
	if ((bits & WEB_ESP_CANCEL) != 0) {
		return WEB_RESULT_CANCELLED;
	}
	return (bits & WEB_ESP_CONNECTED) != 0 ? WEB_RESULT_OK : WEB_RESULT_TIMEOUT;
}

static web_result_t prepare_io(web_esp_context_t *context, esp_http_client_handle_t client, int64_t deadline) {
	if (cancelled(context)) {
		return WEB_RESULT_CANCELLED;
	}
	const int64_t remaining_us = deadline - esp_timer_get_time();
	if (remaining_us <= 0) {
		return WEB_RESULT_TIMEOUT;
	}
	const int timeout = (int)((remaining_us + 999) / 1000);
	return from_esp(esp_http_client_set_timeout_ms(client, timeout));
}

static web_result_t io_failure(esp_http_client_handle_t client) {
	const int error = esp_http_client_get_errno(client);
	return error == ETIMEDOUT || error == EAGAIN ? WEB_RESULT_TIMEOUT : WEB_RESULT_IO_ERROR;
}

static web_result_t exchange(web_esp_context_t *context, esp_http_client_handle_t client, web_response_t *response) {
	const int64_t deadline = esp_timer_get_time() + (int64_t)context->timeout_ms * 1000;
	web_result_t result = prepare_io(context, client, deadline);
	if (result != WEB_RESULT_OK) {
		return result;
	}
	esp_err_t error = esp_http_client_open(client, (int)context->request.body_size);
	if (error != ESP_OK) {
		return error == ESP_ERR_HTTP_CONNECT && esp_http_client_get_errno(client) == ETIMEDOUT ? WEB_RESULT_TIMEOUT : from_esp(error);
	}
	size_t sent = 0;
	while (sent < context->request.body_size) {
		result = prepare_io(context, client, deadline);
		if (result != WEB_RESULT_OK) {
			return result;
		}
		const int count = esp_http_client_write(client, (const char *)context->request.body + sent, (int)(context->request.body_size - sent));
		if (count <= 0) {
			return io_failure(client);
		}
		sent += (size_t)count;
	}
	result = prepare_io(context, client, deadline);
	if (result != WEB_RESULT_OK) {
		return result;
	}
	const int64_t header_result = esp_http_client_fetch_headers(client);
	if (header_result < 0) {
		return header_result == -ESP_ERR_HTTP_EAGAIN ? WEB_RESULT_TIMEOUT : io_failure(client);
	}
	response->status_code = esp_http_client_get_status_code(client);
	uint8_t chunk[512];
	/* Always drain read(): fetch_headers may already have cached the entire
	 * body, in which case is_complete_data_received is true before the first read. */
	for (;;) {
		result = prepare_io(context, client, deadline);
		if (result != WEB_RESULT_OK) {
			return result;
		}
		const int count = esp_http_client_read(client, (char *)chunk, sizeof(chunk));
		if (count < 0) {
			return count == -ESP_ERR_HTTP_EAGAIN ? WEB_RESULT_TIMEOUT : io_failure(client);
		}
		if (count == 0) {
			return esp_http_client_is_complete_data_received(client) ? WEB_RESULT_OK : WEB_RESULT_IO_ERROR;
		}
		const size_t available = context->rx_capacity - response->body_size;
		const size_t copied = (size_t)count < available ? (size_t)count : available;
		memcpy(context->rx_buffer + response->body_size, chunk, copied);
		response->body_size += copied;
		if ((size_t)count > available) {
			return WEB_RESULT_BUFFER_TOO_SMALL;
		}
	}
}

static void worker(void *arg) {
	web_esp_context_t *context = arg;
	web_response_t response = {.body = context->rx_buffer};
	response.result = wait_for_connection(context);
	esp_http_client_handle_t client = NULL;
	if (response.result == WEB_RESULT_OK) {
		esp_http_client_config_t config = {
			.url = context->request.url,
			.method = context->method == WEB_METHOD_GET ? HTTP_METHOD_GET : HTTP_METHOD_POST,
			.timeout_ms = (int)context->timeout_ms,
			.disable_auto_redirect = true,
			.cert_pem = context->config.ca_cert_pem,
			.username = context->request.username,
			.password = context->request.password,
			.auth_type = context->request.username != NULL ? HTTP_AUTH_TYPE_BASIC : HTTP_AUTH_TYPE_NONE,
		};
#if CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
		if (config.cert_pem == NULL && context->config.use_crt_bundle) {
			config.crt_bundle_attach = esp_crt_bundle_attach;
		}
#endif
		client = esp_http_client_init(&config);
		response.result = client == NULL ? WEB_RESULT_NO_MEMORY : WEB_RESULT_OK;
	}
	if (client != NULL) {
		/* Explicit default for binary POSTs; callers may override via headers. */
		if (context->method == WEB_METHOD_POST) {
			response.result = from_esp(esp_http_client_set_header(client, "Content-Type", "application/octet-stream"));
		}
		for (size_t i = 0; i < context->request.header_count && response.result == WEB_RESULT_OK; ++i) {
			response.result = from_esp(esp_http_client_set_header(client, context->request.headers[i].name, context->request.headers[i].value));
		}
		if (response.result == WEB_RESULT_OK) {
			response.result = exchange(context, client, &response);
		}
		esp_http_client_cleanup(client);
	}
	if (cancelled(context)) {
		response.result = WEB_RESULT_CANCELLED;
	}
	/* Publish only after HTTP cleanup. Cache the queue: after send, the owner
	 * may reap completion, destroy/reuse context and delete the queue. */
	QueueHandle_t queue = context->completion_queue;
	xQueueSend(queue, &response, 0);
	/* No accesses to context or queue after publication. */
	vTaskDelete(NULL);
}

static web_result_t start(void *arg, web_method_t method, const web_request_t *request, uint8_t *rx_buffer, size_t rx_capacity, uint32_t timeout_ms) {
	web_esp_context_t *context = arg;
	if (context == NULL || !context->initialized) {
		return WEB_RESULT_NOT_INITIALIZED;
	}
	if (context->active) {
		return WEB_RESULT_BUSY;
	}
	if (timeout_ms > INT_MAX || request->body_size > INT_MAX) {
		return WEB_RESULT_INVALID_ARGUMENT;
	}
#if !CONFIG_ESP_HTTP_CLIENT_ENABLE_BASIC_AUTH
	if (request->username != NULL) {
		return WEB_RESULT_NOT_SUPPORTED;
	}
#endif
#if !CONFIG_ESP_HTTP_CLIENT_ENABLE_HTTPS
	if (strncmp(request->url, "https://", 8) == 0) {
		return WEB_RESULT_NOT_SUPPORTED;
	}
#endif
	if (strncmp(request->url, "https://", 8) == 0 && context->config.ca_cert_pem == NULL) {
#if CONFIG_MBEDTLS_CERTIFICATE_BUNDLE
		if (!context->config.use_crt_bundle) {
			return WEB_RESULT_NOT_SUPPORTED;
		}
#else
		return WEB_RESULT_NOT_SUPPORTED;
#endif
	}
	context->request = *request;
	context->method = method;
	context->rx_buffer = rx_buffer;
	context->rx_capacity = rx_capacity;
	context->timeout_ms = timeout_ms;
	xEventGroupClearBits(context->events, WEB_ESP_CANCEL);
	context->active = true;
	if (xTaskCreate(worker, "volk_web", context->config.task_stack_size, context, tskIDLE_PRIORITY + 1, NULL) != pdPASS) {
		context->active = false;
		context->request = (web_request_t){0};
		return WEB_RESULT_NO_MEMORY;
	}
	return WEB_RESULT_OK;
}

static web_result_t poll(void *arg, web_response_t *response, bool *complete) {
	web_esp_context_t *context = arg;
	*complete = xQueueReceive(context->completion_queue, response, 0) == pdTRUE;
	if (*complete) {
		context->active = false;
		context->request = (web_request_t){0};
	}
	return WEB_RESULT_OK;
}

static web_result_t cancel(void *arg) {
	web_esp_context_t *context = arg;
	xEventGroupSetBits(context->events, WEB_ESP_CANCEL);
	return WEB_RESULT_OK;
}

web_esp_config_t web_esp_default_configuration(void) {
	return (web_esp_config_t){
		.connection_type = WEB_ESP_CONNECTION_EXISTING,
		.connect_timeout_ms = 10000U,
		.task_stack_size = 6144U,
		.use_crt_bundle = true,
	};
}

web_adapter_t web_esp_create(web_esp_context_t *context, const web_esp_config_t *config) {
	if (context == NULL || config == NULL || context->initialized || context->events != NULL || context->completion_queue != NULL) {
		return (web_adapter_t){0};
	}
	context->config = *config;
	return (web_adapter_t){.context = context, .initialize = initialize, .shutdown = shutdown, .start = start, .poll = poll, .cancel = cancel};
}
