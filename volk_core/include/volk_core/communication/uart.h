#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "volk_core/subscriptions/subscriptions.h"
#include "volk_core/system/logger.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum uart_result_t { UART_RESULT_OK = 0, UART_RESULT_BUSY, UART_RESULT_INVALID_ARGUMENT, UART_RESULT_NOT_INITIALIZED, UART_RESULT_BUFFER_TOO_SMALL, UART_RESULT_IO_ERROR, UART_RESULT_RX_OVERFLOW, UART_RESULT_RX_LINE_ERROR } uart_result_t;

/* One adapter belongs to one UART instance. Runtime operations must not wait for
 * incoming bytes or for a transmission to finish. The adapter buffers RX in the
 * background. Only the owner task/main loop calls these functions. */
typedef struct uart_adapter_t {
	void *context;
	uart_result_t (*initialize)(void *context, uint32_t baud_rate);
	uart_result_t (*shutdown)(void *context);
	uart_result_t (*receive)(void *context, uint8_t *data, size_t capacity, size_t *received_size);
	/* On success, data remains borrowed until completion or abort_transmit. */
	uart_result_t (*transmit)(void *context, const uint8_t *data, size_t size);
	uart_result_t (*transmit_complete)(void *context, bool *complete);
	/* Must stop borrowing the TX buffer before returning. */
	void (*abort_transmit)(void *context);
	uart_result_t (*discard_receive)(void *context);
} uart_adapter_t;

typedef struct uart_setup_t {
	uart_adapter_t adapter;
	uint32_t baud_rate;	   /* Required; zero is invalid. First adapters use 8N1. */
	logger_t *logger;	   /* Optional; must outlive the initialized UART. */
	bool enable_logs;	   /* Disable diagnostic output without disabling callbacks. */
	size_t rx_packet_size; /* > 0: fixed packets; 0: stream chunks. */
	uint8_t *rx_buffer;
	size_t rx_buffer_capacity;
	uint8_t *tx_buffer;
	size_t tx_buffer_capacity;
	void *callback_context;
	/* arg: received bytes; size: uart_get_received_size(), inside this callback. */
	arg_subscription_callback_t on_receive;
	/* arg: transmitted bytes; size: uart_get_transmitted_size(), inside callback. */
	arg_subscription_callback_t on_transmit;
	/* arg: uart_result_t*. All callback arguments are read-only by contract and
	 * valid only during the callback. Callbacks run exclusively in uart_process. */
	arg_subscription_callback_t on_error;
} uart_setup_t;

/* Zero-initialize before the first uart_init. Treat fields as private afterwards.
 * Buffers must be separate, writable and live until uart_deinit succeeds. */
typedef struct uart_t {
	uart_setup_t setup;
	size_t rx_pending_size;
	size_t received_size;
	size_t tx_pending_size;
	size_t transmitted_size;
	uart_result_t last_error;
	bool initialized;
	bool processing;
	bool transmitting;
	bool notifying_transmit;
} uart_t;

uart_result_t uart_init(uart_t *uart, const uart_setup_t *setup);
uart_result_t uart_deinit(uart_t *uart);
/* Copies the entire message or rejects it. One outstanding TX per instance.
 * OK means accepted; on_transmit means the last stop bit has left the UART. */
uart_result_t uart_send(uart_t *uart, const void *data, size_t size);
/* Bounded work: one TX progress check and at most rx_buffer_capacity RX bytes.
 * Call regularly from one owner task/main loop. No recursive processing. */
uart_result_t uart_process(uart_t *uart);
/* Explicitly discard a partial packet and the adapter's buffered RX bytes.
 * Call outside callbacks, after arranging synchronization with the peer. */
uart_result_t uart_reset_receive(uart_t *uart);
size_t uart_get_received_size(const uart_t *uart);
size_t uart_get_transmitted_size(const uart_t *uart);
uart_result_t uart_get_last_error(const uart_t *uart);

#ifdef __cplusplus
}
#endif
