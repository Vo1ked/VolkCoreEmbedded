#include "volk_core/system/logger.h"
#include "volk_core/system/log_sender_uart.h"
#include "volk_core/system/log_sender_esp.h"
#include "fake_rtos.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression) do { if (!(expression)) return __LINE__; } while (0)

typedef struct recording_t {
	unsigned calls;
	TaskHandle_t task;
	log_message_type_t type;
	char tag[LOG_SENDER_TAG_CAPACITY];
	char text[LOG_SENDER_TEXT_CAPACITY];
} recording_t;

static void record(void *context, log_message_type_t type, const char *tag, const char *text) {
	recording_t *output = context;
	++output->calls;
	output->task = xTaskGetCurrentTaskHandle();
	output->type = type;
	snprintf(output->tag, sizeof(output->tag), "%s", tag);
	snprintf(output->text, sizeof(output->text), "%s", text);
}

static int stop_worker(log_sender_rtos_t *worker) {
	TaskHandle_t task = log_sender_rtos_get_task(worker);
	CHECK(!log_sender_rtos_deinit(worker, 0));
	CHECK(!log_sender_rtos_try_send(worker, LOG_MESSAGE_TYPE_LOG, "tag", "after stop"));
	CHECK(log_sender_rtos_get_task(worker) == NULL);
	fake_rtos_run(task);
	CHECK(log_sender_rtos_deinit(worker, 0));
	CHECK(log_sender_rtos_deinit(worker, 0));
	return 0;
}

static int test_queue_copy_and_fanout(void) {
	log_sender_rtos_t workers[2] = {0};
	recording_t outputs[2] = {0};
	log_sender_t senders[2];
	log_sender_rtos_config_t config = log_sender_rtos_default_configuration();
	config.queue_capacity = 1U;
	config.task_stack_size = 4097U;
	for (unsigned i = 0; i < 2; ++i) {
		config.task_priority = i + 2U;
		CHECK(log_sender_rtos_init(&workers[i], (log_sender_t){.context = &outputs[i], .send = record}, &config));
		senders[i] = log_sender_rtos_create(&workers[i]);
		CHECK(workers[i].task->priority == i + 2U);
		CHECK(workers[i].task->stack_depth == 1025U);
	}
	logger_t logger = {0};
	const logger_config_t logging = {.log_senders = senders, .log_sender_count = 2U,
		.enable_logs = true, .log_level = LOGGER_LOG_LEVEL_LOG};
	CHECK(logger_init(&logger, &logging));
	CHECK(logger_add_log_tag(&logger, "tag"));
	char tag[] = "tag", text[] = "first";
	logger_warning(&logger, tag, text);
	tag[0] = 'x';
	text[0] = 'x';
	CHECK(outputs[0].calls == 0U && outputs[1].calls == 0U);
	CHECK(!log_sender_rtos_try_send(&workers[0], LOG_MESSAGE_TYPE_LOG, "tag", "full"));
	fake_rtos_run(workers[1].task);
	CHECK(outputs[1].task == workers[1].task);
	CHECK(outputs[1].type == LOG_MESSAGE_TYPE_WARNING);
	CHECK(strcmp(outputs[1].tag, "tag") == 0 && strcmp(outputs[1].text, "first") == 0);
	logger_error(&logger, "tag", "second"); /* Worker 0 full; worker 1 still accepts. */
	fake_rtos_run(workers[1].task);
	CHECK(outputs[1].calls == 2U && strcmp(outputs[1].text, "second") == 0);
	CHECK(!log_sender_rtos_deinit(&workers[0], 0)); /* Stop marker cannot fit yet. */
	CHECK(!workers[0].stopping);
	fake_rtos_run(workers[0].task);
	CHECK(outputs[0].calls == 1U && strcmp(outputs[0].text, "first") == 0);
	char long_text[LOG_SENDER_TEXT_CAPACITY + 10U];
	memset(long_text, 'a', sizeof(long_text));
	long_text[sizeof(long_text) - 1U] = '\0';
	CHECK(log_sender_rtos_try_send(&workers[0], LOG_MESSAGE_TYPE_LOG, long_text, long_text));
	fake_rtos_run(workers[0].task);
	CHECK(strlen(outputs[0].text) == LOG_SENDER_TEXT_CAPACITY - 1U);
	CHECK(strlen(outputs[0].tag) == LOG_SENDER_TAG_CAPACITY - 1U);
	CHECK(log_sender_rtos_try_send(&workers[0], LOG_MESSAGE_TYPE_LOG, NULL, NULL));
	fake_rtos_run(workers[0].task);
	CHECK(strcmp(outputs[0].tag, "logger") == 0 && outputs[0].text[0] == '\0');
	CHECK(!log_sender_rtos_try_send(&workers[0], (log_message_type_t)99, "tag", "invalid"));
	CHECK(fake_rtos_waiting_sends() == 0U);
	for (unsigned i = 0; i < 2; ++i) {
		CHECK(logger_remove_log_sender(&logger, senders[i]));
		CHECK(stop_worker(&workers[i]) == 0);
	}
	CHECK(fake_rtos_live_allocations() == 0U);
	return 0;
}

static int test_init_failures(void) {
	log_sender_rtos_t worker = {0};
	recording_t output = {0};
	const log_sender_t sink = {.context = &output, .send = record};
	log_sender_rtos_config_t config = log_sender_rtos_default_configuration();
	CHECK(log_sender_rtos_create(&worker).send == NULL);
	CHECK(!log_sender_rtos_init(NULL, sink, &config));
	CHECK(!log_sender_rtos_init(&worker, (log_sender_t){0}, &config));
	CHECK(!log_sender_rtos_init(&worker, sink, NULL));
	for (unsigned failure = 1; failure <= 3; ++failure) {
		fake_rtos_fail_allocation(failure);
		CHECK(!log_sender_rtos_init(&worker, sink, &config));
		CHECK(worker.queue == NULL && worker.task == NULL);
		CHECK(fake_rtos_live_allocations() == 0U);
	}
	config.task_priority = configMAX_PRIORITIES;
	CHECK(!log_sender_rtos_init(&worker, sink, &config));
	config.task_priority = 0;
	config.queue_capacity = 0;
	CHECK(!log_sender_rtos_init(&worker, sink, &config));
	config.queue_capacity = 1;
	config.task_stack_size = UINT32_MAX;
	CHECK(!log_sender_rtos_init(&worker, sink, &config));
	config = log_sender_rtos_default_configuration();
	CHECK(log_sender_rtos_init(&worker, sink, &config));
	CHECK(!log_sender_rtos_init(&worker, sink, &config));
	CHECK(stop_worker(&worker) == 0);
	CHECK(fake_rtos_live_allocations() == 0U);
	return 0;
}

static unsigned esp_calls;
static int esp_level;
static const char *cached_esp_tag;
static char esp_message[384];

void fake_esp_log(int level, const char *tag, const char *format, ...) {
	++esp_calls;
	esp_level = level;
	cached_esp_tag = tag;
	va_list args;
	va_start(args, format);
	vsnprintf(esp_message, sizeof(esp_message), format, args);
	va_end(args);
}

static int test_esp_worker(void) {
	log_sender_rtos_t worker = {0};
	const log_sender_rtos_config_t config = log_sender_rtos_default_configuration();
	const log_sender_t output = log_sender_esp_create_with_config(&worker, &config);
	CHECK(output.send != NULL);
	char tag[] = "module_a";
	output.send(output.context, LOG_MESSAGE_TYPE_LOG, tag, "first");
	CHECK(esp_calls == 0U);
	tag[7] = 'b';
	output.send(output.context, LOG_MESSAGE_TYPE_ERROR, tag, "second");
	fake_rtos_run(worker.task);
	CHECK(esp_calls == 2U && esp_level == 2);
	CHECK(strcmp(esp_message, "[module_b] second") == 0);
	CHECK(stop_worker(&worker) == 0);
	/* ESP's tag cache must remain safe even after the worker stack is gone. */
	CHECK(strcmp(cached_esp_tag, "volk_core") == 0);
	CHECK(fake_rtos_live_allocations() == 0U);
	return 0;
}

typedef struct fake_uart_t {
	unsigned starts, polls, aborts, shutdowns, busy_starts, pending_polls;
	bool stuck, fail_poll, fail_shutdown;
	const uint8_t *borrowed;
	size_t size;
	char frame[384];
} fake_uart_t;

static uart_result_t uart_initialize(void *context, uint32_t baud) {
	(void)context;
	return baud == 115200U ? UART_RESULT_OK : UART_RESULT_INVALID_ARGUMENT;
}
static uart_result_t uart_shutdown(void *context) {
	fake_uart_t *uart = context;
	++uart->shutdowns;
	return uart->fail_shutdown ? UART_RESULT_IO_ERROR : UART_RESULT_OK;
}
static uart_result_t uart_transmit(void *context, const uint8_t *data, size_t size) {
	fake_uart_t *uart = context;
	++uart->starts;
	if (uart->busy_starts > 0U) {
		--uart->busy_starts;
		return UART_RESULT_BUSY;
	}
	uart->borrowed = data;
	uart->size = size;
	return UART_RESULT_OK;
}
static uart_result_t uart_complete(void *context, bool *complete) {
	fake_uart_t *uart = context;
	++uart->polls;
	*complete = false;
	if (uart->fail_poll) return UART_RESULT_IO_ERROR;
	if (uart->stuck) return UART_RESULT_BUSY;
	if (uart->pending_polls > 0U) {
		--uart->pending_polls;
		return UART_RESULT_OK;
	}
	memcpy(uart->frame, uart->borrowed, uart->size);
	uart->frame[uart->size] = '\0';
	uart->borrowed = NULL;
	*complete = true;
	return UART_RESULT_OK;
}
static void uart_abort(void *context) {
	fake_uart_t *uart = context;
	++uart->aborts;
	uart->borrowed = NULL;
}

static int test_uart_worker(void) {
	log_sender_uart_t sender = {0};
	fake_uart_t uart = {.busy_starts = 2, .pending_polls = 2};
	log_sender_uart_config_t config = log_sender_uart_default_configuration();
	config.adapter = (uart_adapter_t){.context = &uart, .initialize = uart_initialize,
		.shutdown = uart_shutdown, .transmit = uart_transmit,
		.transmit_complete = uart_complete, .abort_transmit = uart_abort};
	config.transmit_timeout = 10U;
	log_sender_t output = log_sender_uart_create(&sender, &config);
	CHECK(output.send != NULL);
	CHECK(log_sender_uart_create(&sender, &config).send == NULL);
	output.send(output.context, LOG_MESSAGE_TYPE_WARNING, "test", "message");
	CHECK(uart.starts == 0U);
	fake_rtos_run(sender.worker.task);
	CHECK(strcmp(uart.frame, "[WARNING][test] message\r\n") == 0);
	CHECK(uart.starts == 3U && uart.polls == 3U && uart.aborts == 0U);
	uart.stuck = true;
	output.send(output.context, LOG_MESSAGE_TYPE_LOG, "test", "timeout");
	const TickType_t started = xTaskGetTickCount();
	fake_rtos_run(sender.worker.task);
	CHECK(xTaskGetTickCount() - started == config.transmit_timeout);
	CHECK(uart.aborts == 1U && uart.borrowed == NULL);
	uart.stuck = false;
	uart.fail_poll = true;
	output.send(output.context, LOG_MESSAGE_TYPE_ERROR, "test", "failure");
	fake_rtos_run(sender.worker.task);
	CHECK(uart.aborts == 2U && uart.borrowed == NULL);
	uart.fail_poll = false;
	output.send(output.context, LOG_MESSAGE_TYPE_LOG, "test", "recovered");
	fake_rtos_run(sender.worker.task);
	CHECK(strcmp(uart.frame, "[LOG][test] recovered\r\n") == 0);
	TaskHandle_t task = sender.worker.task;
	CHECK(!log_sender_uart_deinit(&sender, 0));
	CHECK(uart.shutdowns == 0U);
	fake_rtos_run(task);
	uart.fail_shutdown = true;
	CHECK(!log_sender_uart_deinit(&sender, 0));
	CHECK(sender.initialized);
	uart.fail_shutdown = false;
	CHECK(log_sender_uart_deinit(&sender, 0));
	CHECK(!sender.initialized && fake_rtos_live_allocations() == 0U);
	/* Worker allocation failure rolls back the initialized hardware. */
	fake_rtos_fail_allocation(3);
	CHECK(log_sender_uart_create(&sender, &config).send == NULL);
	CHECK(!sender.initialized && fake_rtos_live_allocations() == 0U);
	return 0;
}

int main(void) {
	const int results[] = {test_queue_copy_and_fanout(), test_init_failures(), test_esp_worker(), test_uart_worker()};
	for (size_t i = 0; i < sizeof(results) / sizeof(results[0]); ++i) {
		if (results[i] != 0) {
			fprintf(stderr, "Sender test failed at line %d\n", results[i]);
			return 1;
		}
	}
	return 0;
}
