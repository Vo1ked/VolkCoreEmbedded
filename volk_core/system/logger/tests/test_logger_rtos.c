#include "fake_rtos.h"
#include "volk_core/system/log_sender_esp.h"
#include "volk_core/system/log_sender_uart.h"
#include "volk_core/system/logger.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define CHECK(expression)                                                                                                                                                                                                                                                                                                                                                                                      \
	do {                                                                                                                                                                                                                                                                                                                                                                                                       \
		if (!(expression))                                                                                                                                                                                                                                                                                                                                                                                     \
			return __LINE__;                                                                                                                                                                                                                                                                                                                                                                                   \
	} while (0)

typedef struct recording_t {
	unsigned calls;
	TaskHandle_t task;
	log_message_type_t type;
	char tag[LOGGER_TAG_CAPACITY];
	char text[LOGGER_TEXT_CAPACITY];
} recording_t;

static void record(void *context, log_message_type_t type, const char *tag, const char *text) {
	recording_t *output = context;
	++output->calls;
	output->task = xTaskGetCurrentTaskHandle();
	output->type = type;
	snprintf(output->tag, sizeof(output->tag), "%s", tag);
	snprintf(output->text, sizeof(output->text), "%s", text);
}

static int stop_logger(logger_t *logger) {
	TaskHandle_t task = logger_get_task(logger);
	CHECK(!logger_deinit(logger, 0));
	CHECK(!logger_try_log(logger, LOG_MESSAGE_TYPE_LOG, "tag", "after stop"));
	CHECK(logger_get_task(logger) == NULL);
	fake_rtos_run(task);
	CHECK(logger_deinit(logger, 0));
	CHECK(logger_deinit(logger, 0));
	CHECK(fake_rtos_live_allocations() == 0U);
	return 0;
}

static int test_queue_copy_and_fanout(void) {
	recording_t outputs[2] = {0};
	const log_sender_t senders[] = {{.context = &outputs[0], .send = record}, {.context = &outputs[1], .send = record}};
	logger_task_config_t task = logger_default_task_configuration();
	task.queue_capacity = 1U;
	task.task_stack_size = 4097U;
	task.task_priority = 2U;
	logger_t logger = {0};
	const logger_config_t config = {.log_senders = senders, .log_sender_count = 2U, .enable_logs = true, .task = &task};
	CHECK(logger_init(&logger, &config));
	CHECK(logger.task->priority == 2U && logger.task->stack_depth == 1025U);
	CHECK(logger_add_log_tag(&logger, "tag"));
	CHECK(logger_add_log_tag(&logger, "logger"));
	char tag[] = "tag", text[] = "first";
	CHECK(logger_try_log(&logger, LOG_MESSAGE_TYPE_WARNING, tag, text));
	tag[0] = 'x';
	text[0] = 'x';
	CHECK(outputs[0].calls == 0U && outputs[1].calls == 0U);
	CHECK(!logger_try_log(&logger, LOG_MESSAGE_TYPE_LOG, "tag", "full"));
	CHECK(!logger_flush(&logger, 0)); /* Barrier cannot fit. */
	CHECK(!logger.flush_pending);
	CHECK(!logger_deinit(&logger, 0)); /* Stop cannot fit either. */
	CHECK(!logger.stopping);
	fake_rtos_run(logger.task);
	for (unsigned i = 0; i < 2; ++i) {
		CHECK(outputs[i].task == logger.task && outputs[i].calls == 1U);
		CHECK(outputs[i].type == LOG_MESSAGE_TYPE_WARNING);
		CHECK(strcmp(outputs[i].tag, "tag") == 0 && strcmp(outputs[i].text, "first") == 0);
	}
	char long_text[LOGGER_TEXT_CAPACITY + 10U];
	memset(long_text, 'a', sizeof(long_text));
	long_text[sizeof(long_text) - 1U] = '\0';
	CHECK(logger_add_log_tag(&logger, long_text));
	CHECK(logger_try_log(&logger, LOG_MESSAGE_TYPE_LOG, long_text, long_text));
	fake_rtos_run(logger.task);
	CHECK(strlen(outputs[0].text) == LOGGER_TEXT_CAPACITY - 1U);
	CHECK(strlen(outputs[0].tag) == LOGGER_TAG_CAPACITY - 1U);
	CHECK(logger_try_log(&logger, LOG_MESSAGE_TYPE_LOG, NULL, NULL));
	fake_rtos_run(logger.task);
	CHECK(strcmp(outputs[0].tag, "logger") == 0 && outputs[0].text[0] == '\0');
	CHECK(!logger_try_log(&logger, (log_message_type_t)99, "tag", "invalid"));
	CHECK(fake_rtos_waiting_sends() == 0U);
	CHECK(stop_logger(&logger) == 0);
	return 0;
}

static int test_init_failures(void) {
	logger_t logger = {0};
	recording_t output = {0};
	logger_task_config_t task = logger_default_task_configuration();
	logger_config_t config = {.log_sender = {.context = &output, .send = record}, .enable_logs = true, .task = &task};
	CHECK(logger_get_task(&logger) == NULL);
	for (unsigned failure = 1; failure <= 4; ++failure) {
		fake_rtos_fail_allocation(failure);
		CHECK(!logger_init(&logger, &config));
		CHECK(!logger.initialized && logger.queue == NULL && logger.task == NULL);
		CHECK(fake_rtos_live_allocations() == 0U);
	}
	task.task_priority = configMAX_PRIORITIES;
	CHECK(!logger_init(&logger, &config));
	task.task_priority = 0;
	task.queue_capacity = 0;
	CHECK(!logger_init(&logger, &config));
	task.queue_capacity = 1;
	task.task_stack_size = UINT32_MAX;
	CHECK(!logger_init(&logger, &config));
	task = logger_default_task_configuration();
	CHECK(logger_init(&logger, &config));
	CHECK(!logger_init(&logger, &config));
	CHECK(stop_logger(&logger) == 0);
	return 0;
}

static logger_t *active_logger;
static bool self_flush, self_deinit;
static void record_active(void *context, log_message_type_t type, const char *tag, const char *text) {
	self_flush = logger_flush(active_logger, 0);
	self_deinit = logger_deinit(active_logger, 0);
	record(context, type, tag, text);
}

static int test_flush_and_stop(void) {
	logger_t logger = {0};
	recording_t output = {0};
	const logger_config_t config = {.log_sender = {.context = &output, .send = record_active}, .enable_logs = true};
	active_logger = &logger;
	CHECK(!logger_flush(&logger, 0));
	CHECK(logger_init(&logger, &config));
	CHECK(logger_add_log_tag(&logger, "tag"));
	logger_log(&logger, "tag", "before barrier");
	CHECK(!logger_flush(&logger, 0));
	CHECK(logger.flush_pending && output.calls == 0U);
	CHECK(!logger_flush(&logger, 0)); /* No duplicate barrier on retry. */
	fake_rtos_run(logger.task);
	CHECK(!self_flush && !self_deinit);
	CHECK(logger_flush(&logger, 0));
	CHECK(!logger.flush_pending && output.calls == 1U);
	logger_log(&logger, "tag", "after flush");
	CHECK(!logger_flush(&logger, 0));
	/* Stop must also handle a pending flush and drain the last message. */
	CHECK(stop_logger(&logger) == 0);
	CHECK(output.calls == 2U && strcmp(output.text, "after flush") == 0);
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
	logger_t logger = {0};
	const logger_config_t config = {.log_sender = log_sender_esp_create(), .enable_logs = true};
	CHECK(logger_init(&logger, &config));
	CHECK(logger_add_log_tag(&logger, "module_a"));
	CHECK(logger_add_log_tag(&logger, "module_b"));
	char tag[] = "module_a";
	logger_log(&logger, tag, "first");
	CHECK(esp_calls == 0U);
	tag[7] = 'b';
	logger_error(&logger, tag, "second");
	fake_rtos_run(logger.task);
	CHECK(esp_calls == 2U && esp_level == 2);
	CHECK(strcmp(esp_message, "[module_b] second") == 0);
	CHECK(stop_logger(&logger) == 0);
	CHECK(strcmp(cached_esp_tag, "volk_core") == 0);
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
	if (uart->fail_poll)
		return UART_RESULT_IO_ERROR;
	if (uart->stuck)
		return UART_RESULT_BUSY;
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
	config.adapter = (uart_adapter_t){.context = &uart, .initialize = uart_initialize, .shutdown = uart_shutdown, .transmit = uart_transmit, .transmit_complete = uart_complete, .abort_transmit = uart_abort};
	config.transmit_timeout = 10U;
	log_sender_t output = log_sender_uart_create(&sender, &config);
	CHECK(output.send != NULL);
	logger_t logger = {0};
	const logger_config_t logging = {.log_sender = output, .enable_logs = true};
	CHECK(logger_init(&logger, &logging));
	CHECK(logger_add_log_tag(&logger, "test"));
	CHECK(log_sender_uart_create(&sender, &config).send == NULL);
	logger_try_log(&logger, LOG_MESSAGE_TYPE_WARNING, "test", "message");
	CHECK(uart.starts == 0U);
	fake_rtos_run(logger.task);
	CHECK(strcmp(uart.frame, "[WARNING][test] message\r\n") == 0);
	CHECK(uart.starts == 3U && uart.polls == 3U && uart.aborts == 0U);
	uart.stuck = true;
	logger_try_log(&logger, LOG_MESSAGE_TYPE_LOG, "test", "timeout");
	const TickType_t started = xTaskGetTickCount();
	fake_rtos_run(logger.task);
	CHECK(xTaskGetTickCount() - started == config.transmit_timeout);
	CHECK(uart.aborts == 1U && uart.borrowed == NULL);
	uart.stuck = false;
	uart.fail_poll = true;
	logger_try_log(&logger, LOG_MESSAGE_TYPE_ERROR, "test", "failure");
	fake_rtos_run(logger.task);
	CHECK(uart.aborts == 2U && uart.borrowed == NULL);
	uart.fail_poll = false;
	logger_try_log(&logger, LOG_MESSAGE_TYPE_LOG, "test", "recovered");
	fake_rtos_run(logger.task);
	CHECK(strcmp(uart.frame, "[LOG][test] recovered\r\n") == 0);
	CHECK(stop_logger(&logger) == 0);
	CHECK(uart.shutdowns == 0U);
	uart.fail_shutdown = true;
	CHECK(!log_sender_uart_deinit(&sender));
	CHECK(sender.initialized);
	uart.fail_shutdown = false;
	CHECK(log_sender_uart_deinit(&sender));
	CHECK(!sender.initialized && fake_rtos_live_allocations() == 0U);
	return 0;
}

int main(void) {
	const int results[] = {test_queue_copy_and_fanout(), test_init_failures(), test_flush_and_stop(), test_esp_worker(), test_uart_worker()};
	for (size_t i = 0; i < sizeof(results) / sizeof(results[0]); ++i) {
		if (results[i] != 0) {
			fprintf(stderr, "Sender test failed at line %d\n", results[i]);
			return 1;
		}
	}
	return 0;
}
