#pragma once

#ifndef UART_STM_HAL_HEADER
#define UART_STM_HAL_HEADER "stm32f4xx_hal.h"
#endif
#include UART_STM_HAL_HEADER

#include "volk_core/communication/uart.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Interrupt-based adapter, initially targeting STM32F4 HAL. No DMA required.
 * CubeMX/application owns peripheral clocks, GPIO alternate functions, NVIC and
 * the IRQ handler forwarding to HAL_UART_IRQHandler. This adapter owns traffic. */
typedef struct uart_stm_context_t {
	UART_HandleTypeDef *handle;
	uint8_t *rx_ring;
	size_t rx_ring_capacity; /* One slot is reserved to distinguish full/empty. */
	volatile size_t rx_head;
	volatile size_t rx_tail;
	volatile uart_result_t rx_error;
	uint8_t rx_byte;
	const uint8_t *tx_data;
	size_t tx_size;
	size_t tx_offset;
	volatile bool initialized;
} uart_stm_context_t;

uart_adapter_t uart_stm_create(uart_stm_context_t *context, UART_HandleTypeDef *handle, uint8_t *rx_ring, size_t rx_ring_capacity);
/* Forward the matching HAL callbacks here. These functions only buffer bytes
 * and errors; they never call user subscriptions from an interrupt. */
void uart_stm_on_receive(uart_stm_context_t *context, UART_HandleTypeDef *handle);
void uart_stm_on_error(uart_stm_context_t *context, UART_HandleTypeDef *handle);

#ifdef __cplusplus
}
#endif
