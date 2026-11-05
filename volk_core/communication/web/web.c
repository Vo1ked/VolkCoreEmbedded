#include "volk_core/communication/web.h"

#include <string.h>

static void log_failure(web_t *web, web_result_t result) {
	web->last_error = result;
	if (web->setup.enable_logs && web->setup.logger != NULL && result != WEB_RESULT_BUSY && result != WEB_RESULT_OK) {
		logger_error(web->setup.logger, "web", web_result_text(result));
	}
}

const char *web_result_text(web_result_t result) {
	switch (result) {
	case WEB_RESULT_OK: return "success";
	case WEB_RESULT_BUSY: return "busy";
	case WEB_RESULT_INVALID_ARGUMENT: return "invalid argument";
	case WEB_RESULT_NOT_INITIALIZED: return "not initialized";
	case WEB_RESULT_NO_MEMORY: return "no memory";
	case WEB_RESULT_NOT_SUPPORTED: return "not supported";
	case WEB_RESULT_CONNECTION_ERROR: return "connection error";
	case WEB_RESULT_TIMEOUT: return "timeout";
	case WEB_RESULT_BUFFER_TOO_SMALL: return "response buffer too small";
	case WEB_RESULT_CANCELLED: return "cancelled";
	case WEB_RESULT_IO_ERROR: return "adapter I/O error";
	default: return "unknown error";
	}
}

web_setup_t web_default_configuration(web_adapter_t adapter) {
	return (web_setup_t){.adapter = adapter, .timeout_ms = 10000U};
}

web_result_t web_init(web_t *web, const web_setup_t *setup) {
	if (web == NULL || setup == NULL) {
		return WEB_RESULT_INVALID_ARGUMENT;
	}
	if (web->initialized) {
		return WEB_RESULT_BUSY;
	}
	const web_adapter_t *adapter = &setup->adapter;
	if (setup->rx_buffer == NULL || setup->rx_buffer_capacity == 0U || setup->timeout_ms == 0U ||
		adapter->initialize == NULL || adapter->shutdown == NULL || adapter->start == NULL || adapter->poll == NULL || adapter->cancel == NULL) {
		return WEB_RESULT_INVALID_ARGUMENT;
	}
	const web_setup_t configuration = *setup;
	const web_result_t result = adapter->initialize(adapter->context);
	if (result != WEB_RESULT_OK) {
		return result;
	}
	*web = (web_t){.setup = configuration, .initialized = true};
	return WEB_RESULT_OK;
}

web_result_t web_deinit(web_t *web) {
	if (web == NULL || !web->initialized) {
		return WEB_RESULT_NOT_INITIALIZED;
	}
	if (web->active || web->processing) {
		return WEB_RESULT_BUSY;
	}
	const web_result_t result = web->setup.adapter.shutdown(web->setup.adapter.context);
	if (result == WEB_RESULT_OK) {
		*web = (web_t){0};
	} else {
		log_failure(web, result);
	}
	return result;
}

static bool valid_request(const web_request_t *request, web_method_t method) {
	if (request == NULL || request->url == NULL ||
		(strncmp(request->url, "http://", 7) != 0 && strncmp(request->url, "https://", 8) != 0) ||
		(request->header_count > 0U && request->headers == NULL) ||
		(request->body_size > 0U && request->body == NULL) ||
		(method == WEB_METHOD_GET && request->body_size > 0U) ||
		((request->username == NULL) != (request->password == NULL))) {
		return false;
	}
	const char *host = request->url + (request->url[4] == 's' ? 8 : 7);
	if (host[0] == '\0' || host[0] == '/' || host[0] == '?' || host[0] == '#' ||
		strpbrk(request->url, " \t\r\n") != NULL) {
		return false;
	}
	for (size_t i = 0; i < request->header_count; ++i) {
		const web_header_t *header = &request->headers[i];
		if (header->name == NULL || header->name[0] == '\0' || header->value == NULL ||
			strpbrk(header->name, "\r\n:") != NULL || strpbrk(header->value, "\r\n") != NULL) {
			return false;
		}
	}
	return true;
}

static web_result_t start_request(web_t *web, const web_request_t *request, web_method_t method) {
	if (web == NULL || !web->initialized) {
		return WEB_RESULT_NOT_INITIALIZED;
	}
	if (web->active || web->processing) {
		return WEB_RESULT_BUSY;
	}
	if (!valid_request(request, method)) {
		return WEB_RESULT_INVALID_ARGUMENT;
	}
	web->request = *request;
	const web_result_t result = web->setup.adapter.start(web->setup.adapter.context, method, &web->request,
		web->setup.rx_buffer, web->setup.rx_buffer_capacity, web->setup.timeout_ms);
	if (result == WEB_RESULT_OK) {
		web->active = true;
		web->cancelling = false;
		web->last_error = WEB_RESULT_OK;
	} else {
		web->request = (web_request_t){0};
		log_failure(web, result);
	}
	return result;
}

web_result_t web_get(web_t *web, const web_request_t *request) { return start_request(web, request, WEB_METHOD_GET); }
web_result_t web_post(web_t *web, const web_request_t *request) { return start_request(web, request, WEB_METHOD_POST); }

web_result_t web_process(web_t *web) {
	if (web == NULL || !web->initialized) {
		return WEB_RESULT_NOT_INITIALIZED;
	}
	if (web->processing) {
		return WEB_RESULT_BUSY;
	}
	if (!web->active) {
		return WEB_RESULT_OK;
	}
	web->processing = true;
	web_response_t response = {0};
	bool complete = false;
	web_result_t result = web->setup.adapter.poll(web->setup.adapter.context, &response, &complete);
	if (result == WEB_RESULT_BUSY || (result == WEB_RESULT_OK && !complete)) {
		web->processing = false;
		return WEB_RESULT_OK;
	}
	if (result != WEB_RESULT_OK) {
		response = (web_response_t){.result = result};
	} else if (response.body_size > web->setup.rx_buffer_capacity ||
		(response.body_size > 0U && response.body != web->setup.rx_buffer)) {
		response = (web_response_t){.result = WEB_RESULT_IO_ERROR};
	}
	if (web->cancelling) {
		response.result = WEB_RESULT_CANCELLED;
	}
	result = response.result;
	log_failure(web, result);
	web->active = false;
	web->cancelling = false;
	if (web->request.on_complete != NULL) {
		web->request.on_complete(web->request.callback_context, &response);
	}
	web->request = (web_request_t){0};
	web->processing = false;
	return result;
}

web_result_t web_cancel(web_t *web) {
	if (web == NULL || !web->initialized) {
		return WEB_RESULT_NOT_INITIALIZED;
	}
	if (web->processing) {
		return WEB_RESULT_BUSY;
	}
	if (!web->active || web->cancelling) {
		return WEB_RESULT_OK;
	}
	const web_result_t result = web->setup.adapter.cancel(web->setup.adapter.context);
	if (result == WEB_RESULT_OK) {
		web->cancelling = true;
	} else {
		log_failure(web, result);
	}
	return result;
}

bool web_is_busy(const web_t *web) { return web != NULL && (web->active || web->processing); }
web_result_t web_get_last_error(const web_t *web) { return web != NULL ? web->last_error : WEB_RESULT_INVALID_ARGUMENT; }
