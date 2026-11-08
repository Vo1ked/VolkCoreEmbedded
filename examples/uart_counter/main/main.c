#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "volk_core/communication/uart.h"
#include "volk_core/communication/uart_esp.h"
#include "volk_core/system/log_sender_esp.h"
#include "volk_core/system/logger.h"

#define COUNTER_PACKET_SIZE 4U
#define COUNTER_INTERVAL_US 500000

static const char *const tag = "uart_example";

typedef struct counter_example_t {
	uart_t uart;
	logger_t logger;
	uint32_t next_counter;
	int64_t next_send_time;
	bool send_pending;
} counter_example_t;

static counter_example_t example;
static uart_esp_context_t uart_context;
static uint8_t receive_buffer[256];
static uint8_t transmit_buffer[256];

/* This interpretation belongs to the application, not to the UART module. */
static uint32_t decode_counter(const uint8_t *packet) { return (uint32_t)packet[0] | ((uint32_t)packet[1] << 8) | ((uint32_t)packet[2] << 16) | ((uint32_t)packet[3] << 24); }

static void log_counter(logger_t *logger, const char *action, uint32_t counter) {
	char message[80];
	snprintf(message, sizeof(message), "%s: %lu", action, (unsigned long)counter);
	logger_log(logger, tag, message);
}

static void log_error(logger_t *logger, const char *action, uart_result_t error) {
	char message[96];
	snprintf(message, sizeof(message), "%s: %d", action, (int)error);
	logger_error(logger, tag, message);
}

static void on_receive(void *context, void *arg) {
	counter_example_t *state = context;
	const uint8_t *packet = arg;
	if (uart_get_received_size(&state->uart) != COUNTER_PACKET_SIZE) {
		return;
	}
	const uint32_t counter = decode_counter(packet);
	log_counter(&state->logger, "Received", counter);
	state->next_counter = counter + 1U;
	state->next_send_time = esp_timer_get_time() + COUNTER_INTERVAL_US;
	state->send_pending = true;
}

static void on_transmit(void *context, void *arg) {
	counter_example_t *state = context;
	const uint8_t *packet = arg;
	log_counter(&state->logger, "Transmission complete", decode_counter(packet));
}

static void on_error(void *context, void *arg) {
	counter_example_t *state = context;
	const uart_result_t error = *(const uart_result_t *)arg;
	/* The module logs the error itself; the application handles recovery policy. */
	if (error == UART_RESULT_RX_OVERFLOW || error == UART_RESULT_RX_LINE_ERROR) {
		logger_warning(&state->logger, tag, "Restart both peers to align fixed packets after receive data loss");
	}
}

void app_main(void) {
	const logger_config_t logger_configuration = {.log_sender = log_sender_esp_create(), .enable_logs = true, .log_level = LOGGER_LOG_LEVEL_LOG};
	if (!logger_init(&example.logger, &logger_configuration) || !logger_add_log_tag(&example.logger, tag) || !logger_add_log_tag(&example.logger, "uart")) {
		return;
	}
	const uart_setup_t setup = {
		.adapter = uart_esp_create(&uart_context, UART_NUM_1, 17, 18, 512U),
		.baud_rate = 115200U,
		.logger = &example.logger,
		.enable_logs = true,
		.rx_packet_size = COUNTER_PACKET_SIZE,
		.rx_buffer = receive_buffer,
		.rx_buffer_capacity = sizeof(receive_buffer),
		.tx_buffer = transmit_buffer,
		.tx_buffer_capacity = sizeof(transmit_buffer),
		.callback_context = &example,
		.on_receive = on_receive,
		.on_transmit = on_transmit,
		.on_error = on_error,
	};
	const uart_result_t result = uart_init(&example.uart, &setup);
	if (result != UART_RESULT_OK) {
		log_error(&example.logger, "UART initialization failed", result);
		return;
	}
	logger_log(&example.logger, tag, "UART1: 115200 8N1, TX GPIO17, RX GPIO18, 4-byte counter");
	example.send_pending = true; /* Like the classroom example, ESP starts with zero. */
	while (true) {
		uart_process(&example.uart);
		if (example.send_pending && esp_timer_get_time() >= example.next_send_time) {
			const uint32_t value = example.next_counter;
			const uint8_t packet[COUNTER_PACKET_SIZE] = {(uint8_t)value, (uint8_t)(value >> 8), (uint8_t)(value >> 16), (uint8_t)(value >> 24)};
			const uart_result_t send_result = uart_send(&example.uart, packet, sizeof(packet));
			if (send_result == UART_RESULT_OK) {
				example.send_pending = false;
			} else if (send_result != UART_RESULT_BUSY) {
				log_error(&example.logger, "Cannot send counter", send_result);
				example.send_pending = false;
			}
		}
		/* No wait for a peer here; RX continues in the driver between calls. */
		vTaskDelay(1);
	}
}
