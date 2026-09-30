#include "volk_core/communication/uart_esp.h"

#include <limits.h>

#include "driver/gpio.h"
#include "freertos/queue.h"

static uart_result_t initialize(void *context, uint32_t baud_rate) {
	uart_esp_context_t *esp = context;
	if (esp == NULL || baud_rate == 0U || baud_rate > INT_MAX || esp->port < UART_NUM_0 || esp->port >= UART_NUM_MAX 
	|| !GPIO_IS_VALID_OUTPUT_GPIO(esp->tx_pin) || !GPIO_IS_VALID_GPIO(esp->rx_pin) || esp->tx_pin == esp->rx_pin) {
		return UART_RESULT_INVALID_ARGUMENT;
	}
	if (esp->rx_buffer_capacity <= UART_HW_FIFO_LEN(esp->port) || esp->rx_buffer_capacity > INT_MAX || esp->event_queue_capacity == 0U || esp->event_queue_capacity > INT_MAX) {
		return UART_RESULT_INVALID_ARGUMENT;
	}
	if (esp->initialized || uart_is_driver_installed(esp->port)) {
		return UART_RESULT_BUSY;
	}
	const uart_config_t configuration = {.baud_rate = (int)baud_rate, .data_bits = UART_DATA_8_BITS, .parity = UART_PARITY_DISABLE, .stop_bits = UART_STOP_BITS_1, .flow_ctrl = UART_HW_FLOWCTRL_DISABLE, .source_clk = UART_SCLK_DEFAULT};
	if (uart_driver_install(esp->port, (int)esp->rx_buffer_capacity, 0, (int)esp->event_queue_capacity, &esp->event_queue, 0) != ESP_OK) {
		return UART_RESULT_IO_ERROR;
	}
	if (uart_param_config(esp->port, &configuration) != ESP_OK 
	|| uart_set_pin(esp->port, esp->tx_pin, esp->rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
		uart_driver_delete(esp->port);
		esp->event_queue = NULL;
		return UART_RESULT_IO_ERROR;
	}
	esp->tx_data = NULL;
	esp->tx_size = 0U;
	esp->tx_offset = 0U;
	esp->initialized = true;
	return UART_RESULT_OK;
}

static void abort_transmit(void *context) {
	uart_esp_context_t *esp = context;
	/* Bytes already copied to the hardware FIFO may still leave the wire. */
	esp->tx_data = NULL;
	esp->tx_size = 0U;
	esp->tx_offset = 0U;
}

static uart_result_t shutdown(void *context) {
	uart_esp_context_t *esp = context;
	if (uart_driver_delete(esp->port) != ESP_OK) {
		return UART_RESULT_IO_ERROR;
	}
	abort_transmit(esp);
	esp->event_queue = NULL;
	esp->initialized = false;
	return UART_RESULT_OK;
}

static uart_result_t receive_errors(uart_esp_context_t *esp) {
	/* A saturated queue could hide a lost error notification: discard rather
	 * than silently joining packets across an unknown discontinuity. */
	uart_result_t result = uxQueueMessagesWaiting(esp->event_queue) >= esp->event_queue_capacity ? UART_RESULT_RX_OVERFLOW : UART_RESULT_OK;
	uart_event_t event;
	for (size_t i = 0U; i < esp->event_queue_capacity && xQueueReceive(esp->event_queue, &event, 0) == pdTRUE; i++) {
		if (event.type == UART_FIFO_OVF || event.type == UART_BUFFER_FULL) {
			result = UART_RESULT_RX_OVERFLOW;
		} else if ((event.type == UART_FRAME_ERR || event.type == UART_PARITY_ERR || event.type == UART_BREAK) && result == UART_RESULT_OK) {
			result = UART_RESULT_RX_LINE_ERROR;
		}
	}
	return result;
}

static uart_result_t receive(void *context, uint8_t *data, size_t capacity, size_t *received_size) {
	uart_esp_context_t *esp = context;
	*received_size = 0U;
	uart_result_t result = receive_errors(esp);
	if (result != UART_RESULT_OK) {
		return result;
	}
	const size_t requested = capacity > INT_MAX ? INT_MAX : capacity;
	const int received = uart_read_bytes(esp->port, data, (uint32_t)requested, 0);
	if (received < 0) {
		return UART_RESULT_IO_ERROR;
	}
	result = receive_errors(esp);
	if (result == UART_RESULT_OK) {
		*received_size = (size_t)received;
	}
	return result;
}

static uart_result_t transmit(void *context, const uint8_t *data, size_t size) {
	uart_esp_context_t *esp = context;
	if (esp->tx_data != NULL) {
		return UART_RESULT_BUSY;
	}
	esp->tx_data = data;
	esp->tx_size = size;
	esp->tx_offset = 0U;
	return UART_RESULT_OK;
}

static uart_result_t transmit_complete(void *context, bool *complete) {
	uart_esp_context_t *esp = context;
	*complete = false;
	if (esp->tx_offset < esp->tx_size) {
		const size_t remaining = esp->tx_size - esp->tx_offset;
		const size_t chunk = remaining > UART_HW_FIFO_LEN(esp->port) ? UART_HW_FIFO_LEN(esp->port) : remaining;
		/* With exclusive port ownership the driver's TX lock is uncontended.
		 * uart_write_bytes is deliberately not used: it can wait for buffer space. */
		const int sent = uart_tx_chars(esp->port, (const char *)esp->tx_data + esp->tx_offset, (uint32_t)chunk);
		if (sent < 0) {
			return UART_RESULT_IO_ERROR;
		}
		esp->tx_offset += (size_t)sent;
	}
	if (esp->tx_offset == esp->tx_size) {
		const esp_err_t result = uart_wait_tx_done(esp->port, 0);
		if (result == ESP_OK) {
			abort_transmit(esp);
			*complete = true;
		} else if (result != ESP_ERR_TIMEOUT) {
			return UART_RESULT_IO_ERROR;
		}
	}
	return UART_RESULT_OK;
}

static uart_result_t discard_receive(void *context) {
	uart_esp_context_t *esp = context;
	if (uart_flush_input(esp->port) != ESP_OK) {
		return UART_RESULT_IO_ERROR;
	}
	xQueueReset(esp->event_queue);
	return UART_RESULT_OK;
}

uart_adapter_t uart_esp_create(uart_esp_context_t *context, uart_port_t port, int tx_pin, int rx_pin, size_t rx_buffer_capacity) {
	if (context == NULL) {
		return (uart_adapter_t){0};
	}
	*context = (uart_esp_context_t){.port = port, .tx_pin = tx_pin, .rx_pin = rx_pin, .rx_buffer_capacity = rx_buffer_capacity, .event_queue_capacity = 32U};
	return (uart_adapter_t){.context = context, .initialize = initialize, .shutdown = shutdown, 
	.receive = receive, .transmit = transmit, .transmit_complete = transmit_complete, .abort_transmit = abort_transmit, .discard_receive = discard_receive};
}
