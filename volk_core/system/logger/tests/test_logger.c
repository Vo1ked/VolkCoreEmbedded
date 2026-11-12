#include "volk_core/system/logger.h"

#include "fake_rtos.h"
#include <stdio.h>
#include <string.h>

#define CHECK(expression)                                                                                                                                                                                                                                                                                                                                                                                      \
	do {                                                                                                                                                                                                                                                                                                                                                                                                       \
		if (!(expression)) {                                                                                                                                                                                                                                                                                                                                                                                   \
			return __LINE__;                                                                                                                                                                                                                                                                                                                                                                                   \
		}                                                                                                                                                                                                                                                                                                                                                                                                      \
	} while (0)

typedef struct recording_sender_t {
	size_t calls;
	log_message_type_t type;
	char tag[LOGGER_TAG_CAPACITY];
	char text[LOGGER_TEXT_CAPACITY];
} recording_sender_t;

static void record_message(void *context, log_message_type_t type, const char *tag, const char *text) {
	recording_sender_t *sender = context;
	++sender->calls;
	sender->type = type;
	snprintf(sender->tag, sizeof(sender->tag), "%s", tag);
	snprintf(sender->text, sizeof(sender->text), "%s", text);
}

static logger_config_t configuration_for(recording_sender_t *sender) {
	return (logger_config_t){
		.log_sender = {.context = sender, .send = record_message},
		.enable_logs = true,
		.log_level = LOGGER_LOG_LEVEL_LOG,
	};
}

static void send_all_levels(logger_t *logger, const char *tag) {
	logger_log(logger, tag, "log");
	if (logger_get_task(logger) != NULL)
		fake_rtos_run(logger_get_task(logger));
	logger_warning(logger, tag, "warning");
	if (logger_get_task(logger) != NULL)
		fake_rtos_run(logger_get_task(logger));
	logger_error(logger, tag, "error");
	if (logger_get_task(logger) != NULL)
		fake_rtos_run(logger_get_task(logger));
}

static int stop_logger(logger_t *logger) {
	TaskHandle_t task = logger_get_task(logger);
	CHECK(!logger_deinit(logger, 0));
	fake_rtos_run(task);
	CHECK(logger_deinit(logger, 0));
	CHECK(fake_rtos_live_allocations() == 0U);
	return 0;
}

static int test_levels_and_enable(void) {
	recording_sender_t sender = {0};
	logger_t logger = {0};
	logger_config_t configuration = configuration_for(&sender);
	CHECK(logger_init(&logger, &configuration));
	CHECK(logger_add_log_tag(&logger, "uart"));
	const logger_log_level_t levels[] = {LOGGER_LOG_LEVEL_LOG, LOGGER_LOG_LEVEL_WARNING, LOGGER_LOG_LEVEL_ERROR, LOGGER_LOG_LEVEL_NONE};
	const size_t expected_calls[][3] = {{1, 1, 1}, {0, 1, 1}, {0, 0, 1}, {0, 0, 0}};
	for (size_t index = 0; index < sizeof(levels) / sizeof(levels[0]); ++index) {
		logger.configuration.log_level = levels[index];
		sender.calls = 0;
		logger_log(&logger, "uart", "log");
		if (logger_get_task(&logger) != NULL)
			fake_rtos_run(logger_get_task(&logger));
		CHECK(sender.calls == expected_calls[index][0]);
		if (sender.calls != 0) {
			CHECK(sender.type == LOG_MESSAGE_TYPE_LOG);
		}
		sender.calls = 0;
		logger_warning(&logger, "uart", "warning");
		if (logger_get_task(&logger) != NULL)
			fake_rtos_run(logger_get_task(&logger));
		CHECK(sender.calls == expected_calls[index][1]);
		if (sender.calls != 0) {
			CHECK(sender.type == LOG_MESSAGE_TYPE_WARNING);
		}
		sender.calls = 0;
		logger_error(&logger, "uart", "error");
		if (logger_get_task(&logger) != NULL)
			fake_rtos_run(logger_get_task(&logger));
		CHECK(sender.calls == expected_calls[index][2]);
		if (sender.calls != 0) {
			CHECK(sender.type == LOG_MESSAGE_TYPE_ERROR);
		}
	}

	logger.configuration.log_level = LOGGER_LOG_LEVEL_WARNING;
	logger.configuration.enable_logs = false;
	sender.calls = 0;
	send_all_levels(&logger, "uart");
	CHECK(sender.calls == 0);
	logger.configuration.enable_logs = true;
	send_all_levels(&logger, "uart");
	CHECK(sender.calls == 2);

	configuration.enable_logs = false;
	CHECK(stop_logger(&logger) == 0);
	CHECK(logger_init(&logger, &configuration));
	CHECK(logger_add_log_tag(&logger, "uart"));
	sender.calls = 0;
	send_all_levels(&logger, "uart");
	CHECK(sender.calls == 0);
	configuration.enable_logs = true;
	configuration.log_level = LOGGER_LOG_LEVEL_NONE;
	CHECK(stop_logger(&logger) == 0);
	CHECK(logger_init(&logger, &configuration));
	CHECK(logger_add_log_tag(&logger, "uart"));
	send_all_levels(&logger, "uart");
	CHECK(sender.calls == 0);
	logger.configuration.log_level = LOGGER_LOG_LEVEL_LOG;
	send_all_levels(&logger, "uart");
	CHECK(sender.calls == 3);
	CHECK(stop_logger(&logger) == 0);
	return 0;
}

static int test_tag_filter(void) {
	recording_sender_t sender = {0};
	logger_t logger = {0};
	const logger_config_t configuration = configuration_for(&sender);
	CHECK(logger_init(&logger, &configuration));
	send_all_levels(&logger, "uart");
	CHECK(sender.calls == 0);
	char registered_tag[] = "uart";
	char matching_tag[] = "uart";
	CHECK(logger_add_log_tag(&logger, registered_tag));
	CHECK(logger_add_log_tag(&logger, matching_tag));
	CHECK(logger_add_log_tag(&logger, "spi"));
	CHECK(logger.log_tag_count == 2);
	send_all_levels(&logger, "i2c");
	send_all_levels(&logger, "UART");
	send_all_levels(&logger, "uar");
	send_all_levels(&logger, "uart_extra");
	CHECK(sender.calls == 0);
	logger_warning(&logger, matching_tag, "message");
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 1);
	CHECK(sender.type == LOG_MESSAGE_TYPE_WARNING);
	CHECK(strcmp(sender.tag, "uart") == 0);
	CHECK(strcmp(sender.text, "message") == 0);
	CHECK(logger_remove_log_tag(&logger, matching_tag));
	CHECK(!logger_remove_log_tag(&logger, matching_tag));
	send_all_levels(&logger, "uart");
	CHECK(sender.calls == 1);
	logger_log(&logger, "spi", "retained tag");
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 2);
	CHECK(logger_remove_log_tag(&logger, "spi"));
	send_all_levels(&logger, "spi");
	CHECK(sender.calls == 2);
	CHECK(logger.log_tag_count == 0);
	CHECK(logger_add_log_tag(&logger, "uart"));
	logger_log(&logger, "uart", "restored tag");
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 3);
	CHECK(stop_logger(&logger) == 0);
	return 0;
}

static int test_capacity_and_reinitialization(void) {
	recording_sender_t sender = {0};
	logger_t logger = {0};
	const logger_config_t configuration = configuration_for(&sender);
	char tags[LOGGER_MAXIMUM_LOG_TAGS_COUNT][24];
	CHECK(logger_init(&logger, &configuration));
	for (size_t index = 0; index < LOGGER_MAXIMUM_LOG_TAGS_COUNT; ++index) {
		snprintf(tags[index], sizeof(tags[index]), "module_%u", (unsigned)index);
		CHECK(logger_add_log_tag(&logger, tags[index]));
	}
	CHECK(!logger_add_log_tag(&logger, "overflow"));
	CHECK(logger_add_log_tag(&logger, "module_0"));
	CHECK(logger.log_tag_count == LOGGER_MAXIMUM_LOG_TAGS_COUNT);
	const size_t removed = LOGGER_MAXIMUM_LOG_TAGS_COUNT / 2U;
	CHECK(logger_remove_log_tag(&logger, tags[removed]));
	CHECK(logger_add_log_tag(&logger, "replacement"));
	for (size_t index = 0; index < LOGGER_MAXIMUM_LOG_TAGS_COUNT; ++index) {
		sender.calls = 0;
		logger_error(&logger, tags[index], "capacity");
		if (logger_get_task(&logger) != NULL)
			fake_rtos_run(logger_get_task(&logger));
		CHECK(sender.calls == (index == removed ? 0U : 1U));
	}
	sender.calls = 0;
	logger_error(&logger, "overflow", "rejected");
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 0);
	logger_error(&logger, "replacement", "accepted");
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 1);
	CHECK(!logger_init(&logger, &logger.configuration));
	CHECK(stop_logger(&logger) == 0);
	CHECK(logger_init(&logger, &configuration));
	CHECK(logger.log_tag_count == 0);
	sender.calls = 0;
	send_all_levels(&logger, "replacement");
	CHECK(sender.calls == 0);
	CHECK(logger_add_log_tag(&logger, "replacement"));
	logger_log(&logger, "replacement", "after reinitialization");
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 1);
	CHECK(stop_logger(&logger) == 0);
	return 0;
}

static int test_invalid_inputs_and_defaults(void) {
	recording_sender_t sender = {0};
	logger_t logger = {0};
	logger_config_t configuration = configuration_for(&sender);
	CHECK(!logger_init(NULL, &configuration));
	CHECK(!logger_init(&logger, NULL));
	CHECK(!logger_add_log_tag(NULL, "uart"));
	CHECK(!logger_remove_log_tag(NULL, "uart"));
	CHECK(!logger_add_log_tag(&logger, "uart"));
	CHECK(!logger_remove_log_tag(&logger, "uart"));
	send_all_levels(NULL, NULL);
	send_all_levels(&logger, NULL);
	CHECK(sender.calls == 0);
	configuration.log_sender.send = NULL;
	CHECK(!logger_init(&logger, &configuration));
	configuration = configuration_for(&sender);
	configuration.log_level = (logger_log_level_t)-1;
	CHECK(!logger_init(&logger, &configuration));
	configuration.log_level = (logger_log_level_t)99;
	CHECK(!logger_init(&logger, &configuration));
	configuration.log_level = LOGGER_LOG_LEVEL_LOG;
	CHECK(logger_init(&logger, &configuration));
	CHECK(!logger_add_log_tag(&logger, NULL));
	CHECK(!logger_add_log_tag(&logger, ""));
	CHECK(!logger_remove_log_tag(&logger, NULL));
	CHECK(!logger_remove_log_tag(&logger, ""));
	CHECK(!logger_remove_log_tag(&logger, "absent"));
	logger_log(&logger, NULL, NULL);
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 0);
	CHECK(logger_add_log_tag(&logger, "logger"));
	logger_log(&logger, NULL, NULL);
	if (logger_get_task(&logger) != NULL)
		fake_rtos_run(logger_get_task(&logger));
	CHECK(sender.calls == 1);
	CHECK(strcmp(sender.tag, "logger") == 0);
	CHECK(strcmp(sender.text, "") == 0);
	sender.calls = 0;
	send_all_levels(&logger, "");
	CHECK(sender.calls == 0);
	logger.configuration.log_level = (logger_log_level_t)99;
	send_all_levels(&logger, NULL);
	CHECK(sender.calls == 0);
	logger.configuration.log_level = LOGGER_LOG_LEVEL_LOG;
	CHECK(logger_remove_log_sender(&logger, configuration.log_sender));
	send_all_levels(&logger, NULL);
	CHECK(sender.calls == 0);
	CHECK(stop_logger(&logger) == 0);
	return 0;
}

static int test_multiple_senders(void) {
	recording_sender_t outputs[LOGGER_MAXIMUM_LOG_SENDERS_COUNT + 1U] = {0};
	log_sender_t senders[LOGGER_MAXIMUM_LOG_SENDERS_COUNT + 1U];
	for (size_t i = 0; i < LOGGER_MAXIMUM_LOG_SENDERS_COUNT + 1U; ++i) {
		senders[i] = (log_sender_t){.context = &outputs[i], .send = record_message};
	}
	logger_t logger = {0};
	logger_config_t config = {.log_senders = senders, .log_sender_count = 2U, .enable_logs = true, .log_level = LOGGER_LOG_LEVEL_WARNING};
	CHECK(logger_init(&logger, &config));
	CHECK(logger_add_log_tag(&logger, "test"));
	CHECK(logger_add_log_sender(&logger, senders[0]));
	CHECK(logger.log_sender_count == 2U);
	send_all_levels(&logger, "test");
	CHECK(outputs[0].calls == 2U && outputs[1].calls == 2U);
	send_all_levels(&logger, "filtered");
	CHECK(outputs[0].calls == 2U && outputs[1].calls == 2U);
	CHECK(logger_remove_log_sender(&logger, senders[0]));
	CHECK(!logger_remove_log_sender(&logger, senders[0]));
	send_all_levels(&logger, "test");
	CHECK(outputs[0].calls == 2U && outputs[1].calls == 4U);
	CHECK(logger_add_log_sender(&logger, senders[0]));
	for (size_t i = 2; i < LOGGER_MAXIMUM_LOG_SENDERS_COUNT; ++i) {
		CHECK(logger_add_log_sender(&logger, senders[i]));
	}
	CHECK(!logger_add_log_sender(&logger, senders[LOGGER_MAXIMUM_LOG_SENDERS_COUNT]));
	CHECK(!logger_add_log_sender(&logger, (log_sender_t){0}));
	CHECK(!logger_add_log_sender(NULL, senders[0]));
	CHECK(!logger_remove_log_sender(NULL, senders[0]));
	/* Temporary input arrays can change; the logger owns descriptor copies. */
	senders[0] = (log_sender_t){0};
	CHECK(!logger_init(&logger, &logger.configuration));
	CHECK(logger.log_sender_count == LOGGER_MAXIMUM_LOG_SENDERS_COUNT);
	CHECK(logger.log_tag_count == 1U);
	CHECK(logger_add_log_tag(&logger, "test"));
	send_all_levels(&logger, "test");
	CHECK(outputs[0].calls == 4U && outputs[1].calls == 6U);
	config.log_sender_count = LOGGER_MAXIMUM_LOG_SENDERS_COUNT + 1U;
	CHECK(!logger_init(&logger, &config));
	config.log_sender_count = 2U;
	CHECK(!logger_init(&logger, &config)); /* Invalid callback in list. */
	config.log_senders = NULL;
	CHECK(!logger_init(&logger, &config));
	CHECK(logger.log_sender_count == LOGGER_MAXIMUM_LOG_SENDERS_COUNT);
	CHECK(logger.log_tag_count == 1U);
	CHECK(stop_logger(&logger) == 0);
	/* Validate descriptors on a fresh logger too, not only reject a live init. */
	config.log_sender_count = LOGGER_MAXIMUM_LOG_SENDERS_COUNT + 1U;
	CHECK(!logger_init(&logger, &config));
	config.log_sender_count = 2U;
	CHECK(!logger_init(&logger, &config));
	config.log_senders = senders;
	CHECK(!logger_init(&logger, &config)); /* senders[0] was cleared above. */
	CHECK(fake_rtos_live_allocations() == 0U);
	return 0;
}

int main(void) {
	const int results[] = {test_levels_and_enable(), test_tag_filter(), test_capacity_and_reinitialization(), test_invalid_inputs_and_defaults(), test_multiple_senders()};
	for (size_t index = 0; index < sizeof(results) / sizeof(results[0]); ++index) {
		if (results[index] != 0) {
			fprintf(stderr, "Logger test failed at line %d\n", results[index]);
			return 1;
		}
	}
	return 0;
}
