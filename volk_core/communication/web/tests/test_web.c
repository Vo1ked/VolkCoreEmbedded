#include "volk_core/communication/web.h"

#include <string.h>

/* No network, ESP SDK or logger backend is needed for these contract tests. */
void logger_error(logger_t *logger, const char *tag, const char *text) {
	(void)logger;
	(void)tag;
	(void)text;
}

#define CHECK(expression) do { if (!(expression)) { return __LINE__; } } while (0)

typedef struct fake_t {
	web_result_t init_result;
	web_result_t start_result;
	web_result_t poll_result;
	web_result_t cancel_result;
	web_result_t shutdown_result;
	web_response_t response;
	const web_request_t *request;
	uint8_t *rx;
	web_method_t method;
	bool complete;
	unsigned starts;
	unsigned polls;
	unsigned cancels;
	unsigned shutdowns;
} fake_t;

static web_result_t fake_init(void *arg) { return ((fake_t *)arg)->init_result; }
static web_result_t fake_shutdown(void *arg) {
	fake_t *fake = arg;
	++fake->shutdowns;
	return fake->shutdown_result;
}
static web_result_t fake_start(void *arg, web_method_t method, const web_request_t *request, uint8_t *rx, size_t capacity, uint32_t timeout) {
	fake_t *fake = arg;
	++fake->starts;
	fake->request = request;
	fake->method = method;
	fake->rx = rx;
	return capacity == 0 || timeout == 0 ? WEB_RESULT_INVALID_ARGUMENT : fake->start_result;
}
static web_result_t fake_poll(void *arg, web_response_t *response, bool *complete) {
	fake_t *fake = arg;
	++fake->polls;
	*response = fake->response;
	*complete = fake->complete;
	return fake->poll_result;
}
static web_result_t fake_cancel(void *arg) {
	fake_t *fake = arg;
	++fake->cancels;
	return fake->cancel_result;
}
static web_adapter_t fake_adapter(fake_t *fake) {
	return (web_adapter_t){.context = fake, .initialize = fake_init, .shutdown = fake_shutdown,
		.start = fake_start, .poll = fake_poll, .cancel = fake_cancel};
}

typedef struct observer_t {
	web_t *web;
	web_response_t response;
	unsigned calls;
	bool check_reentry;
	bool reentry_guarded;
} observer_t;

static void on_complete(void *arg, void *data) {
	observer_t *observer = arg;
	++observer->calls;
	observer->response = *(const web_response_t *)data;
	if (observer->check_reentry) {
		const web_request_t request = {.url = "http://example.test/"};
		observer->reentry_guarded = web_process(observer->web) == WEB_RESULT_BUSY &&
			web_get(observer->web, &request) == WEB_RESULT_BUSY && web_post(observer->web, &request) == WEB_RESULT_BUSY &&
			web_cancel(observer->web) == WEB_RESULT_BUSY && web_deinit(observer->web) == WEB_RESULT_BUSY;
	}
}

static int run_tests(void) {
	fake_t fake = {0};
	web_t web = {0};
	uint8_t rx[8] = {0};
	web_setup_t setup = web_default_configuration(fake_adapter(&fake));
	setup.rx_buffer = rx;
	setup.rx_buffer_capacity = sizeof(rx);
	observer_t observer = {.web = &web};
	web_request_t request = {.url = "http://example.test/", .on_complete = on_complete, .callback_context = &observer};

	CHECK(web_get(&web, &request) == WEB_RESULT_NOT_INITIALIZED);
	CHECK(web_process(&web) == WEB_RESULT_NOT_INITIALIZED);
	CHECK(web_cancel(&web) == WEB_RESULT_NOT_INITIALIZED);
	CHECK(web_deinit(&web) == WEB_RESULT_NOT_INITIALIZED);
	CHECK(web_init(NULL, &setup) == WEB_RESULT_INVALID_ARGUMENT);
	CHECK(web_init(&web, NULL) == WEB_RESULT_INVALID_ARGUMENT);
	CHECK(web_init(&web, &(web_setup_t){0}) == WEB_RESULT_INVALID_ARGUMENT);
	CHECK(!web_is_busy(NULL));
	fake.init_result = WEB_RESULT_NO_MEMORY;
	CHECK(web_init(&web, &setup) == WEB_RESULT_NO_MEMORY && !web.initialized);
	fake.init_result = WEB_RESULT_OK;
	CHECK(web_init(&web, &setup) == WEB_RESULT_OK);
	CHECK(web_init(&web, &setup) == WEB_RESULT_BUSY);
	CHECK(web_process(&web) == WEB_RESULT_OK && fake.polls == 0);
	CHECK(web_cancel(&web) == WEB_RESULT_OK && fake.cancels == 0);

	/* Invalid input never starts I/O or creates a completion. */
	CHECK(web_get(&web, NULL) == WEB_RESULT_INVALID_ARGUMENT);
	web_request_t invalid = request;
	invalid.url = "ftp://example.test/";
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	invalid.url = "http://";
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	invalid.url = "http:///missing-host";
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	invalid.url = "https://example.test/\r\nInjected";
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	invalid = request;
	invalid.header_count = 1;
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	const web_header_t bad_header = {"X-Test", "value\r\nInjected: yes"};
	invalid.headers = &bad_header;
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	invalid = request;
	invalid.username = "user";
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	invalid = request;
	invalid.body_size = 1;
	CHECK(web_post(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	invalid.body = "x";
	CHECK(web_get(&web, &invalid) == WEB_RESULT_INVALID_ARGUMENT);
	CHECK(fake.starts == 0 && observer.calls == 0);

	/* Rejected start does not leave the instance busy. */
	fake.start_result = WEB_RESULT_NO_MEMORY;
	CHECK(web_get(&web, &request) == WEB_RESULT_NO_MEMORY && !web_is_busy(&web));
	CHECK(observer.calls == 0 && web_get_last_error(&web) == WEB_RESULT_NO_MEMORY);
	fake.start_result = WEB_RESULT_OK;
	CHECK(web_get(&web, &request) == WEB_RESULT_OK);
	CHECK(fake.request != &request && fake.request->on_complete == on_complete);
	CHECK(fake.method == WEB_METHOD_GET && fake.rx == rx && web_is_busy(&web));
	CHECK(web_post(&web, &request) == WEB_RESULT_BUSY);
	CHECK(web_deinit(&web) == WEB_RESULT_BUSY && fake.shutdowns == 0);
	CHECK(web_process(&web) == WEB_RESULT_OK && observer.calls == 0);
	fake.poll_result = WEB_RESULT_BUSY;
	CHECK(web_process(&web) == WEB_RESULT_OK && observer.calls == 0);
	fake.poll_result = WEB_RESULT_OK;
	fake.complete = true;
	rx[0] = 0; rx[1] = 255;
	fake.response = (web_response_t){.result = WEB_RESULT_OK, .status_code = 500, .body = rx, .body_size = 2};
	observer.check_reentry = true;
	CHECK(web_process(&web) == WEB_RESULT_OK);
	CHECK(observer.calls == 1 && observer.response.status_code == 500 && observer.response.body_size == 2);
	CHECK(observer.response.body[1] == 255 && observer.reentry_guarded && !web_is_busy(&web));
	CHECK(web_process(&web) == WEB_RESULT_OK && observer.calls == 1);

	/* POST retains its own handler/context and supports embedded zero bytes. */
	const uint8_t body[] = {0, 1, 0, 2};
	request.body = body;
	request.body_size = sizeof(body);
	CHECK(web_post(&web, &request) == WEB_RESULT_OK && fake.method == WEB_METHOD_POST);
	CHECK(fake.request->body == body && fake.request->body_size == sizeof(body));
	fake.response = (web_response_t){.result = WEB_RESULT_BUFFER_TOO_SMALL, .status_code = 200, .body = rx, .body_size = sizeof(rx)};
	CHECK(web_process(&web) == WEB_RESULT_BUFFER_TOO_SMALL && observer.calls == 2);
	CHECK(observer.response.body_size == sizeof(rx));
	request.body = NULL;
	request.body_size = 0;

	/* Failed cancellation leaves the request active. Successful cancellation
	 * stays active until completion, and overrides an already queued success. */
	fake.complete = false;
	CHECK(web_get(&web, &request) == WEB_RESULT_OK);
	fake.cancel_result = WEB_RESULT_IO_ERROR;
	CHECK(web_cancel(&web) == WEB_RESULT_IO_ERROR && web_is_busy(&web));
	fake.cancel_result = WEB_RESULT_OK;
	CHECK(web_cancel(&web) == WEB_RESULT_OK && web_is_busy(&web));
	CHECK(web_cancel(&web) == WEB_RESULT_OK && fake.cancels == 2);
	CHECK(web_process(&web) == WEB_RESULT_OK && observer.calls == 2);
	fake.complete = true;
	fake.response = (web_response_t){.result = WEB_RESULT_OK, .body = rx};
	CHECK(web_process(&web) == WEB_RESULT_CANCELLED && observer.calls == 3 && !web_is_busy(&web));
	CHECK(web_get_last_error(&web) == WEB_RESULT_CANCELLED);

	/* poll failure, network timeout and corrupt adapter sizes are terminal. */
	CHECK(web_get(&web, &request) == WEB_RESULT_OK);
	fake.poll_result = WEB_RESULT_IO_ERROR;
	CHECK(web_process(&web) == WEB_RESULT_IO_ERROR && observer.calls == 4 && !web_is_busy(&web));
	fake.poll_result = WEB_RESULT_OK;
	CHECK(web_get(&web, &request) == WEB_RESULT_OK);
	fake.response = (web_response_t){.result = WEB_RESULT_TIMEOUT};
	CHECK(web_process(&web) == WEB_RESULT_TIMEOUT && observer.calls == 5);
	CHECK(web_get(&web, &request) == WEB_RESULT_OK);
	fake.response = (web_response_t){.body = rx, .body_size = sizeof(rx) + 1};
	CHECK(web_process(&web) == WEB_RESULT_IO_ERROR && observer.calls == 6);
	CHECK(observer.response.body == NULL && observer.response.body_size == 0);

	/* No callback is also valid; failed shutdown preserves initialized state. */
	request.on_complete = NULL;
	CHECK(web_get(&web, &request) == WEB_RESULT_OK);
	fake.response = (web_response_t){.result = WEB_RESULT_OK};
	CHECK(web_process(&web) == WEB_RESULT_OK && observer.calls == 6);
	fake.shutdown_result = WEB_RESULT_IO_ERROR;
	CHECK(web_deinit(&web) == WEB_RESULT_IO_ERROR && web.initialized);
	fake.shutdown_result = WEB_RESULT_OK;
	CHECK(web_deinit(&web) == WEB_RESULT_OK && !web.initialized);
	CHECK(web_init(&web, &setup) == WEB_RESULT_OK);
	CHECK(web_deinit(&web) == WEB_RESULT_OK);
	CHECK(strcmp(web_result_text(WEB_RESULT_TIMEOUT), "timeout") == 0);
	return 0;
}

#include <stdio.h>
int main(void) {
	const int line = run_tests();
	if (line != 0) {
		fprintf(stderr, "Web contract check failed at line %d\n", line);
		return 1;
	}
	puts("Web contract checks passed");
	return 0;
}
