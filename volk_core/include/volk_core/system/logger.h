#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "volk_core/system/log_sender.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LOGGER_MAXIMUM_LOG_TAGS_COUNT 16U
#define LOGGER_MAXIMUM_LOG_SENDERS_COUNT 4U

typedef enum logger_log_level_t {
	LOGGER_LOG_LEVEL_LOG = LOG_MESSAGE_TYPE_LOG,
	LOGGER_LOG_LEVEL_WARNING = LOG_MESSAGE_TYPE_WARNING,
	LOGGER_LOG_LEVEL_ERROR = LOG_MESSAGE_TYPE_ERROR,
	LOGGER_LOG_LEVEL_NONE
} logger_log_level_t;

typedef struct logger_config_t {
	log_sender_t log_sender;
	bool enable_logs;
	/* Minimum severity; NONE suppresses all messages. */
	logger_log_level_t log_level;
	/* Optional additional senders, copied by init. Legacy log_sender is optional
	 * when this list is nonempty. The total number must fit the sender limit. */
	const log_sender_t *log_senders;
	size_t log_sender_count;
} logger_config_t;

typedef struct logger_t logger_t;

struct logger_t {
	/* enable_logs and log_level may be changed between calls. */
	logger_config_t configuration;
	const char *log_tags[LOGGER_MAXIMUM_LOG_TAGS_COUNT];
	size_t log_tag_count;
	log_sender_t log_senders[LOGGER_MAXIMUM_LOG_SENDERS_COUNT];
	size_t log_sender_count;
	bool initialized;
};

/* Zero-initialize the object. Successful init clears the allowed tags.
 * An empty tag list suppresses all messages. No heap allocation is used.
 * Do not copy/move an initialized logger. Logging may run concurrently with
 * thread-safe senders while configuration/tags/registrations remain unchanged.
 * Serialize all configuration changes against logging calls. Not ISR-safe. */
bool logger_init(logger_t *logger, const logger_config_t *configuration);
/* Identity is (send, context). Duplicate additions succeed without duplication.
 * Registration does not own/start/stop a sender; remove before destroying it.
 * Configure/register/remove outside concurrent logging calls. */
bool logger_add_log_sender(logger_t *logger, log_sender_t sender);
bool logger_remove_log_sender(logger_t *logger, log_sender_t sender);
/* Tags are compared by string content (case-sensitive), not pointer identity.
 * The registered string is borrowed: keep it alive and unchanged until removed
 * or reinitialized. NULL/empty tags are rejected. Adding a duplicate succeeds;
 * adding to a full list or removing an absent tag returns false. */
bool logger_add_log_tag(logger_t *logger, const char *tag);
bool logger_remove_log_tag(logger_t *logger, const char *tag);
/* NULL message tags use "logger" (which must be allowed); NULL text uses "". */
void logger_log(logger_t *logger, const char *tag, const char *text);
void logger_warning(logger_t *logger, const char *tag, const char *text);
void logger_error(logger_t *logger, const char *tag, const char *text);

#ifdef __cplusplus
}
#endif
