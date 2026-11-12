#pragma once

#include "volk_core/communication/uart.h"
#include "volk_core/system/logger.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct log_sender_uart_config_t {
	uart_adapter_t adapter;
	uint32_t baud_rate;
	/* Finite total TX budget in ticks, in [1, portMAX_DELAY / 2].
	 * Polling yields for one tick only while transmitting. */
	TickType_t transmit_timeout;
} log_sender_uart_config_t;

/* Owns a dedicated adapter/port, not a task or queue. Zero-initialize.
 * Only one logger worker may use this sender. Do not share its UART with
 * uart_t, another logger, console or direct driver calls. */
typedef struct log_sender_uart_t {
	log_sender_uart_config_t configuration;
	bool initialized;
} log_sender_uart_t;

/* 115200 baud, one-second TX timeout (at least 1 tick). Supply an adapter. */
log_sender_uart_config_t log_sender_uart_default_configuration(void);
/* Initializes the port. Callback waits for TX completion/abort in logger task. */
log_sender_t log_sender_uart_create(log_sender_uart_t *sender, const log_sender_uart_config_t *configuration);
/* Drain logger and remove sender (or deinit logger) first. False: keep context
 * alive and retry shutdown. No producer/worker may access this sender here. */
bool log_sender_uart_deinit(log_sender_uart_t *sender);

#ifdef __cplusplus
}
#endif
