#pragma once

#include "driver/uart.h"
#include "volk_core/communication/uart.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct uart_esp_context_t {
	uart_port_t port;
	int tx_pin;
	int rx_pin;
	size_t rx_buffer_capacity; /* ESP-IDF RX ring; must exceed hardware FIFO size. */
	size_t event_queue_capacity;
	QueueHandle_t event_queue;
	const uint8_t *tx_data;
	size_t tx_size;
	size_t tx_offset;
	bool initialized;
} uart_esp_context_t;

/* Owns a dedicated port; do not mix with direct driver calls or the console.
 * Create once before uart_init. Driver memory is allocated by ESP-IDF at init. */
uart_adapter_t uart_esp_create(uart_esp_context_t *context, uart_port_t port, int tx_pin, int rx_pin, size_t rx_buffer_capacity);

#ifdef __cplusplus
}
#endif
