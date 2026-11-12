#pragma once

#include "volk_core/system/log_sender.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Synchronous transport callback. Queue and worker belong to logger_t. */
log_sender_t log_sender_esp_create(void);

#ifdef __cplusplus
}
#endif
