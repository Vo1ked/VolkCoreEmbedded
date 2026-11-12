#pragma once

#include "stm32f4xx_hal.h"
#include "volk_core/system/log_sender.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct log_sender_stm_context_t {
	UART_HandleTypeDef *uart_handle;
	uint32_t timeout_milliseconds;
} log_sender_stm_context_t;

/* Synchronous HAL transport with finite timeout (not HAL_MAX_DELAY).
 * Keep context/UART alive until the logger is drained and sender removed.
 * Serialize access to this UART; do not share it between logger workers. */
log_sender_t log_sender_stm_create(log_sender_stm_context_t *context);

#ifdef __cplusplus
}
#endif
