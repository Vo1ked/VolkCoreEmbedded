#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef enum log_message_type_t { LOG_MESSAGE_TYPE_LOG = 0, LOG_MESSAGE_TYPE_WARNING, LOG_MESSAGE_TYPE_ERROR } log_message_type_t;

/* Called sequentially by the logger worker. Consume borrowed strings before
 * returning; do not retain pointers. Must eventually return for flush/deinit.
 * Callback completion does not necessarily mean physical TX has finished.
 * Do not log recursively to the same logger or change its configuration. */
typedef void (*log_send_callback_t)(void *context, log_message_type_t message_type, const char *tag, const char *text);

typedef struct log_sender_t {
	void *context;
	log_send_callback_t send;
} log_sender_t;

#ifdef __cplusplus
}
#endif
