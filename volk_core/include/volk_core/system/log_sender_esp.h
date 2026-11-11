#pragma once

#include "volk_core/system/log_sender_rtos.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Shared process-lifetime worker with default settings, initialized on first
 * call. Call during serialized startup. Returns an empty sender on failure. */
log_sender_t log_sender_esp_create(void);
/* Independent worker, configurable priority/stack/queue. Zero-initialize context;
 * unregister before log_sender_rtos_deinit. Returns empty on failure. */
log_sender_t log_sender_esp_create_with_config(log_sender_rtos_t *context,
	const log_sender_rtos_config_t *configuration);

#ifdef __cplusplus
}
#endif
