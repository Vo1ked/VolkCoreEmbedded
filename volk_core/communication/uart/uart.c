#include "volk_core/communication/uart.h"

#include <stdio.h>
#include <string.h>

static const char *const log_tag = "uart";

static bool logs_enabled(const uart_setup_t *setup) { return setup != NULL && setup->enable_logs && setup->logger != NULL; }

static void log_message(const uart_setup_t *setup, const char *message) {
	if (logs_enabled(setup)) {
		logger_log(setup->logger, log_tag, message);
	}
}

static const char *result_text(uart_result_t result) {
	switch (result) {
	case UART_RESULT_OK:
		return "success";
	case UART_RESULT_BUSY:
		return "busy";
	case UART_RESULT_INVALID_ARGUMENT:
		return "invalid argument";
	case UART_RESULT_NOT_INITIALIZED:
		return "not initialized";
	case UART_RESULT_BUFFER_TOO_SMALL:
		return "buffer too small";
	case UART_RESULT_IO_ERROR:
		return "adapter I/O error";
	case UART_RESULT_RX_OVERFLOW:
		return "receive overflow";
	case UART_RESULT_RX_LINE_ERROR:
		return "receive line error";
	default:
		return "unknown error";
	}
}

static void log_failure(const uart_setup_t *setup, const char *operation, uart_result_t result) {
	/* BUSY is normal backpressure; repeated retries should not flood logs. */
	if (!logs_enabled(setup) || result == UART_RESULT_BUSY) {
		return;
	}
	char message[128];
	snprintf(message, sizeof(message), "%s: %s", operation, result_text(result));
	logger_error(setup->logger, log_tag, message);
}

static bool buffers_overlap(const uart_setup_t *setup) {
	const uintptr_t rx = (uintptr_t)setup->rx_buffer;
	const uintptr_t tx = (uintptr_t)setup->tx_buffer;
	return rx <= tx ? tx - rx < setup->rx_buffer_capacity : rx - tx < setup->tx_buffer_capacity;
}

static bool valid_setup(const uart_setup_t *setup) {
	if (setup == NULL || setup->baud_rate == 0U || setup->rx_buffer == NULL 
	|| setup->tx_buffer == NULL || setup->rx_buffer_capacity == 0U 
	|| setup->tx_buffer_capacity == 0U || setup->rx_packet_size > setup->rx_buffer_capacity) {
		return false;
	}
	const uart_adapter_t *adapter = &setup->adapter;
	return !buffers_overlap(setup) && adapter->initialize != NULL 
	&& adapter->shutdown != NULL && adapter->receive != NULL 
	&& adapter->transmit != NULL && adapter->transmit_complete != NULL 
	&& adapter->abort_transmit != NULL && adapter->discard_receive != NULL;
}

static void notify_error(uart_t *uart, const char *operation, uart_result_t result) {
	uart->last_error = result;
	log_failure(&uart->setup, operation, result);
	if (uart->setup.on_error != NULL) {
		uart->setup.on_error(uart->setup.callback_context, &result);
	}
}

uart_result_t uart_init(uart_t *uart, const uart_setup_t *setup) {
	if (uart == NULL || !valid_setup(setup)) {
		log_failure(setup, "Initialization failed", UART_RESULT_INVALID_ARGUMENT);
		return UART_RESULT_INVALID_ARGUMENT;
	}
	if (uart->initialized) {
		return UART_RESULT_BUSY;
	}
	const uart_setup_t configuration = *setup;
	const uart_result_t result = configuration.adapter.initialize(configuration.adapter.context, configuration.baud_rate);
	if (result != UART_RESULT_OK) {
		log_failure(&configuration, "Initialization failed", result);
		return result;
	}
	*uart = (uart_t){.setup = configuration, .initialized = true};
	log_message(&uart->setup, "Initialized");
	return UART_RESULT_OK;
}

uart_result_t uart_deinit(uart_t *uart) {
	if (uart == NULL || !uart->initialized) {
		return UART_RESULT_NOT_INITIALIZED;
	}
	if (uart->processing) {
		return UART_RESULT_BUSY;
	}
	uart->setup.adapter.abort_transmit(uart->setup.adapter.context);
	uart->transmitting = false;
	uart->tx_pending_size = 0U;
	const uart_result_t result = uart->setup.adapter.shutdown(uart->setup.adapter.context);
	if (result == UART_RESULT_OK) {
		log_message(&uart->setup, "Deinitialized");
		*uart = (uart_t){0};
	} else {
		log_failure(&uart->setup, "Shutdown failed", result);
	}
	return result;
}

uart_result_t uart_send(uart_t *uart, const void *data, size_t size) {
	if (uart == NULL || !uart->initialized) {
		return UART_RESULT_NOT_INITIALIZED;
	}
	if (data == NULL || size == 0U) {
		log_failure(&uart->setup, "Send rejected", UART_RESULT_INVALID_ARGUMENT);
		return UART_RESULT_INVALID_ARGUMENT;
	}
	if (size > uart->setup.tx_buffer_capacity) {
		log_failure(&uart->setup, "Send rejected", UART_RESULT_BUFFER_TOO_SMALL);
		return UART_RESULT_BUFFER_TOO_SMALL;
	}
	/* Protect the bytes passed to on_transmit until that callback returns. */
	if (uart->transmitting || uart->notifying_transmit) {
		return UART_RESULT_BUSY;
	}
	memmove(uart->setup.tx_buffer, data, size);
	const uart_result_t result = uart->setup.adapter.transmit(uart->setup.adapter.context, uart->setup.tx_buffer, size);
	if (result == UART_RESULT_OK) {
		uart->tx_pending_size = size;
		uart->transmitting = true;
		log_message(&uart->setup, "Transmission accepted");
	} else {
		log_failure(&uart->setup, "Send failed", result);
	}
	return result;
}

static uart_result_t process_transmit(uart_t *uart) {
	if (!uart->transmitting) {
		return UART_RESULT_OK;
	}
	bool complete = false;
	const uart_result_t result = uart->setup.adapter.transmit_complete(uart->setup.adapter.context, &complete);
	if (result == UART_RESULT_BUSY) {
		return UART_RESULT_OK;
	}
	if (result != UART_RESULT_OK) {
		uart->setup.adapter.abort_transmit(uart->setup.adapter.context);
		uart->transmitting = false;
		uart->tx_pending_size = 0U;
		notify_error(uart, "Transmission failed", result);
		return result;
	}
	if (!complete) {
		return UART_RESULT_OK;
	}
	uart->transmitting = false;
	uart->transmitted_size = uart->tx_pending_size;
	uart->tx_pending_size = 0U;
	uart->notifying_transmit = true;
	log_message(&uart->setup, "Transmission completed");
	if (uart->setup.on_transmit != NULL) {
		uart->setup.on_transmit(uart->setup.callback_context, uart->setup.tx_buffer);
	}
	uart->notifying_transmit = false;
	uart->transmitted_size = 0U;
	return UART_RESULT_OK;
}

static uart_result_t process_receive(uart_t *uart) {
	size_t received = 0U;
	const size_t capacity = uart->setup.rx_buffer_capacity - uart->rx_pending_size;
	uart_result_t result = uart->setup.adapter.receive(uart->setup.adapter.context, uart->setup.rx_buffer + uart->rx_pending_size, capacity, &received);
	if (result == UART_RESULT_BUSY) {
		return UART_RESULT_OK;
	}
	if (result == UART_RESULT_OK && received > capacity) {
		result = UART_RESULT_IO_ERROR;
	}
	if (result != UART_RESULT_OK) {
		uart->rx_pending_size = 0U;
		/* Never join bytes across a reported gap or line error. */
		const uart_result_t discard_result = uart->setup.adapter.discard_receive(uart->setup.adapter.context);
		notify_error(uart, "Receive failed", result);
		if (discard_result != UART_RESULT_OK) {
			notify_error(uart, "Receive recovery failed", discard_result);
		}
		return result;
	}
	uart->rx_pending_size += received;
	const size_t packet_size = uart->setup.rx_packet_size == 0U ? uart->rx_pending_size : uart->setup.rx_packet_size;
	size_t consumed = 0U;
	while (packet_size > 0U && uart->rx_pending_size - consumed >= packet_size) {
		uart->received_size = packet_size;
		log_message(&uart->setup, uart->setup.rx_packet_size == 0U ? "Data received" : "Packet received");
		if (uart->setup.on_receive != NULL) {
			uart->setup.on_receive(uart->setup.callback_context, uart->setup.rx_buffer + consumed);
		}
		uart->received_size = 0U;
		consumed += packet_size;
	}
	uart->rx_pending_size -= consumed;
	if (uart->rx_pending_size > 0U && consumed > 0U) {
		memmove(uart->setup.rx_buffer, uart->setup.rx_buffer + consumed, uart->rx_pending_size);
	}
	return UART_RESULT_OK;
}

uart_result_t uart_process(uart_t *uart) {
	if (uart == NULL || !uart->initialized) {
		return UART_RESULT_NOT_INITIALIZED;
	}
	if (uart->processing) {
		return UART_RESULT_BUSY;
	}
	uart->processing = true;
	const uart_result_t transmit_result = process_transmit(uart);
	const uart_result_t receive_result = process_receive(uart);
	uart->processing = false;
	return transmit_result != UART_RESULT_OK ? transmit_result : receive_result;
}

uart_result_t uart_reset_receive(uart_t *uart) {
	if (uart == NULL || !uart->initialized) {
		return UART_RESULT_NOT_INITIALIZED;
	}
	if (uart->processing) {
		return UART_RESULT_BUSY;
	}
	uart->rx_pending_size = 0U;
	const uart_result_t result = uart->setup.adapter.discard_receive(uart->setup.adapter.context);
	if (result == UART_RESULT_OK) {
		log_message(&uart->setup, "Receive buffer reset");
	} else {
		log_failure(&uart->setup, "Receive reset failed", result);
	}
	return result;
}

size_t uart_get_received_size(const uart_t *uart) { return uart != NULL ? uart->received_size : 0U; }

size_t uart_get_transmitted_size(const uart_t *uart) { return uart != NULL ? uart->transmitted_size : 0U; }

uart_result_t uart_get_last_error(const uart_t *uart) { return uart != NULL ? uart->last_error : UART_RESULT_INVALID_ARGUMENT; }
