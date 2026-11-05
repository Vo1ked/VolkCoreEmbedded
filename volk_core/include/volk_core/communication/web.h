#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "volk_core/subscriptions/subscriptions.h"
#include "volk_core/system/logger.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum web_result_t {
	WEB_RESULT_OK = 0,
	WEB_RESULT_BUSY,
	WEB_RESULT_INVALID_ARGUMENT,
	WEB_RESULT_NOT_INITIALIZED,
	WEB_RESULT_NO_MEMORY,
	WEB_RESULT_NOT_SUPPORTED,
	WEB_RESULT_CONNECTION_ERROR,
	WEB_RESULT_TIMEOUT,
	WEB_RESULT_BUFFER_TOO_SMALL,
	WEB_RESULT_CANCELLED,
	WEB_RESULT_IO_ERROR
} web_result_t;

typedef enum web_method_t { WEB_METHOD_GET = 0, WEB_METHOD_POST } web_method_t;

typedef struct web_header_t {
	const char *name;
	const char *value;
} web_header_t;

/* HTTP status is independent of result: a complete 404/500 response is OK.
 * body is binary (not NUL-terminated). On failure it may contain a prefix.
 * The response and its body are read-only and valid only during on_complete. */
typedef struct web_response_t {
	web_result_t result;
	int status_code; /* 0 if no response headers were received. */
	const uint8_t *body;
	size_t body_size;
} web_response_t;

typedef struct web_request_t {
	const char *url; /* Absolute http:// or https:// URL. */
	const web_header_t *headers;
	size_t header_count;
	const void *body; /* Used by POST; binary data is supported. */
	size_t body_size;
	/* Optional HTTP Basic credentials; use HTTPS for credentials. Both or neither.
	 * Wi-Fi credentials belong to the platform adapter, not to this request. */
	const char *username;
	const char *password;
	void *callback_context;
	arg_subscription_callback_t on_complete; /* arg: const web_response_t*. */
} web_request_t;

/* One adapter per web_t. start/poll/cancel must not wait for network I/O.
 * start borrows the request, its pointees and RX buffer until poll returns
 * complete=true. On start failure nothing remains borrowed. poll errors other
 * than BUSY also release all borrowed memory; BUSY means still pending.
 * A completed response uses the supplied RX buffer.
 * cancel requests cooperative cancellation; poll still has to reap completion.
 * shutdown is called only with no active request; failure preserves resources.
 * initialize must clean up if it fails. No callbacks from inside the adapter. */
typedef struct web_adapter_t {
	void *context;
	web_result_t (*initialize)(void *context);
	web_result_t (*shutdown)(void *context);
	web_result_t (*start)(void *context, web_method_t method, const web_request_t *request, uint8_t *rx_buffer, size_t rx_capacity, uint32_t timeout_ms);
	web_result_t (*poll)(void *context, web_response_t *response, bool *complete);
	web_result_t (*cancel)(void *context);
} web_adapter_t;

typedef struct web_setup_t {
	web_adapter_t adapter;
	uint8_t *rx_buffer;
	size_t rx_buffer_capacity;
	uint32_t timeout_ms; /* Required, > 0. Network I/O budget; see adapter contract. */
	logger_t *logger; /* Optional; must outlive the initialized web_t. */
	bool enable_logs;
} web_setup_t;

/* Zero-initialize web and adapter context. Do not copy initialized instances.
 * One owner task/main loop calls all public functions. This is not a task lock.
 * Setup and request structs are copied; their pointees remain borrowed.
 * Keep request strings, headers, body and callback context alive and unchanged
 * until completion. RX storage must not overlap request data or object storage. */
typedef struct web_t {
	web_setup_t setup;
	web_request_t request;
	web_result_t last_error;
	bool initialized;
	bool active;
	bool processing;
	bool cancelling;
} web_t;

/* Defaults: 10-second I/O budget, logs disabled. Supply an RX buffer afterwards. */
web_setup_t web_default_configuration(web_adapter_t adapter);
web_result_t web_init(web_t *web, const web_setup_t *setup);
/* BUSY while active: cancel if desired, process until completion, then deinit. */
web_result_t web_deinit(web_t *web);
/* OK means accepted, not delivered. Exactly one completion per accepted request.
 * One active request; a second returns BUSY. No callback on immediate rejection.
 * GET rejects a nonempty body. on_complete may be NULL. */
web_result_t web_get(web_t *web, const web_request_t *request);
web_result_t web_post(web_t *web, const web_request_t *request);
/* One nonblocking poll; callbacks run only here, on the owner's task.
 * Reentry, start, cancel and deinit from callbacks return BUSY. */
web_result_t web_process(web_t *web);
/* Nonblocking. An accepted cancellation completes through web_process with
 * CANCELLED, possibly after the adapter's current blocking I/O call finishes. */
web_result_t web_cancel(web_t *web);
bool web_is_busy(const web_t *web);
web_result_t web_get_last_error(const web_t *web);
const char *web_result_text(web_result_t result);

#ifdef __cplusplus
}
#endif
