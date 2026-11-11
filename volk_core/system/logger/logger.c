#include "volk_core/system/logger.h"
#include <string.h>

static const char *const default_log_tag = "logger";

static bool is_valid_log_level(logger_log_level_t level) {
	return level == LOGGER_LOG_LEVEL_LOG || level == LOGGER_LOG_LEVEL_WARNING ||
		   level == LOGGER_LOG_LEVEL_ERROR || level == LOGGER_LOG_LEVEL_NONE;
}

static size_t find_log_tag(const logger_t *logger, const char *tag) {
	for (size_t index = 0; index < logger->log_tag_count; ++index) {
		if (strcmp(logger->log_tags[index], tag) == 0) {
			return index;
		}
	}
	return logger->log_tag_count;
}

static void send(logger_t *logger, log_message_type_t message_type, const char *tag, const char *text) {
	if (logger == NULL || !logger->initialized ||
		!logger->configuration.enable_logs) {
		return;
	}

	const logger_log_level_t level = logger->configuration.log_level;
	if (!is_valid_log_level(level) || level == LOGGER_LOG_LEVEL_NONE ||
		(int)message_type < (int)level) {
		return;
	}

	const char *effective_tag = tag == NULL ? default_log_tag : tag;
	if (find_log_tag(logger, effective_tag) == logger->log_tag_count) {
		return;
	}

	for (size_t index = 0; index < logger->log_sender_count; ++index) {
		const log_sender_t sender = logger->log_senders[index];
		sender.send(sender.context, message_type, effective_tag, text == NULL ? "" : text);
	}
}

bool logger_init(logger_t *logger, const logger_config_t *configuration) {
	if (logger == NULL || configuration == NULL ||
		!is_valid_log_level(configuration->log_level) ||
		configuration->log_sender_count > LOGGER_MAXIMUM_LOG_SENDERS_COUNT ||
		(configuration->log_sender_count != 0U && configuration->log_senders == NULL)) {
		return false;
	}
	/* Validate/build locally so failed initialization preserves the old logger,
	 * including when configuration aliases logger.configuration. */
	logger_t next = {.configuration = *configuration, .initialized = true};
	if (configuration->log_sender.send != NULL) {
		logger_add_log_sender(&next, configuration->log_sender);
	}
	for (size_t index = 0; index < configuration->log_sender_count; ++index) {
		if (!logger_add_log_sender(&next, configuration->log_senders[index])) {
			return false;
		}
	}
	if (next.log_sender_count == 0U) {
		return false;
	}
	*logger = next;
	/* Retain a self-contained snapshot, never the caller's temporary array. */
	logger->configuration.log_sender = (log_sender_t){0};
	logger->configuration.log_senders = logger->log_senders;
	logger->configuration.log_sender_count = logger->log_sender_count;
	return true;
}

static size_t find_log_sender(const logger_t *logger, log_sender_t sender) {
	for (size_t index = 0; index < logger->log_sender_count; ++index) {
		if (logger->log_senders[index].send == sender.send &&
			logger->log_senders[index].context == sender.context) {
			return index;
		}
	}
	return logger->log_sender_count;
}

bool logger_add_log_sender(logger_t *logger, log_sender_t sender) {
	if (logger == NULL || !logger->initialized || sender.send == NULL) {
		return false;
	}
	if (find_log_sender(logger, sender) < logger->log_sender_count) {
		return true;
	}
	if (logger->log_sender_count == LOGGER_MAXIMUM_LOG_SENDERS_COUNT) {
		return false;
	}
	logger->log_senders[logger->log_sender_count++] = sender;
	logger->configuration.log_sender_count = logger->log_sender_count;
	return true;
}

bool logger_remove_log_sender(logger_t *logger, log_sender_t sender) {
	if (logger == NULL || !logger->initialized || sender.send == NULL) {
		return false;
	}
	const size_t index = find_log_sender(logger, sender);
	if (index == logger->log_sender_count) {
		return false;
	}
	for (size_t next = index + 1U; next < logger->log_sender_count; ++next) {
		logger->log_senders[next - 1U] = logger->log_senders[next];
	}
	logger->log_senders[--logger->log_sender_count] = (log_sender_t){0};
	logger->configuration.log_sender_count = logger->log_sender_count;
	return true;
}

bool logger_add_log_tag(logger_t *logger, const char *tag) {
	if (logger == NULL || !logger->initialized || tag == NULL ||
		tag[0] == '\0') {
		return false;
	}
	if (find_log_tag(logger, tag) < logger->log_tag_count) {
		return true;
	}
	if (logger->log_tag_count == LOGGER_MAXIMUM_LOG_TAGS_COUNT) {
		return false;
	}
	logger->log_tags[logger->log_tag_count++] = tag;
	return true;
}

bool logger_remove_log_tag(logger_t *logger, const char *tag) {
	if (logger == NULL || !logger->initialized || tag == NULL ||
		tag[0] == '\0') {
		return false;
	}
	const size_t index = find_log_tag(logger, tag);
	if (index == logger->log_tag_count) {
		return false;
	}
	for (size_t next = index + 1U; next < logger->log_tag_count; ++next) {
		logger->log_tags[next - 1U] = logger->log_tags[next];
	}
	logger->log_tags[--logger->log_tag_count] = NULL;
	return true;
}

void logger_log(logger_t *logger, const char *tag, const char *text) {
	send(logger, LOG_MESSAGE_TYPE_LOG, tag, text);
}

void logger_warning(logger_t *logger, const char *tag, const char *text) {
	send(logger, LOG_MESSAGE_TYPE_WARNING, tag, text);
}

void logger_error(logger_t *logger, const char *tag, const char *text) {
	send(logger, LOG_MESSAGE_TYPE_ERROR, tag, text);
}
