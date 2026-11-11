#pragma once

#include <stdint.h>

#include "stm32f4xx_hal.h"
#include "volk_core/system/log_sender_rtos.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct log_sender_stm_context_t {
	UART_HandleTypeDef *uart_handle;
	uint32_t timeout_milliseconds;
	log_sender_rtos_t worker;
} log_sender_stm_context_t;

log_sender_t log_sender_stm_create(log_sender_stm_context_t *context);
/* Zero-initialize context, set UART/finite HAL timeout, then create once.
 * Unregister and call log_sender_rtos_deinit(&context->worker, timeout) before
 * releasing context/UART. HAL transmit runs exclusively in the worker. */
log_sender_t log_sender_stm_create_with_config(log_sender_stm_context_t *context,
	const log_sender_rtos_config_t *configuration);

#ifdef __cplusplus
}
#endif
