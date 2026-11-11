#pragma once

#include "volk_core/communication/uart.h"
#include "volk_core/system/log_sender_rtos.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct log_sender_uart_config_t {
	uart_adapter_t adapter;
	uint32_t baud_rate;
	/* Finite total budget for starting/completing each transmission, in ticks.
	 * Must be in [1, portMAX_DELAY / 2]. Polling yields for one tick. */
	TickType_t transmit_timeout;
	log_sender_rtos_config_t task;
} log_sender_uart_config_t;

/* Owns a dedicated adapter/port (not a shared uart_t or console UART).
 * Zero-initialize; context and adapter context must outlive successful deinit.
 * Only its worker accesses TX. Uses the adapter directly, avoiding recursive
 * UART diagnostic logging. No uart_process calls are needed by the application. */
typedef struct log_sender_uart_t {
	log_sender_rtos_t worker;
	log_sender_uart_config_t configuration;
	bool initialized;
} log_sender_uart_t;

/* 115200 baud, one-second TX timeout (at least 1 tick), default worker settings.
 * The caller must supply an adapter. */
log_sender_uart_config_t log_sender_uart_default_configuration(void);
/* Initializes the port and starts a worker. Returns empty on failure. */
log_sender_t log_sender_uart_create(log_sender_uart_t *sender,
	const log_sender_uart_config_t *configuration);
/* Unregister/stop producers first. False: retry later, keep all contexts alive.
 * Drains queued messages, then shuts down the adapter. */
bool log_sender_uart_deinit(log_sender_uart_t *sender, TickType_t timeout);

#ifdef __cplusplus
}
#endif
