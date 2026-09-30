#include "volk_core/communication/uart_stm.h"

static uint32_t lock_interrupts(void) {
	const uint32_t state = __get_PRIMASK();
	__disable_irq();
	return state;
}

static void unlock_interrupts(uint32_t state) { __set_PRIMASK(state); }

static size_t next_index(size_t index, size_t capacity) { return index + 1U == capacity ? 0U : index + 1U; }

static void pause_receive(uart_stm_context_t *stm, uart_result_t error) {
	if (stm->rx_error == UART_RESULT_OK || error == UART_RESULT_RX_OVERFLOW) {
		stm->rx_error = error;
	}
	__HAL_UART_DISABLE_IT(stm->handle, UART_IT_RXNE);
	__HAL_UART_DISABLE_IT(stm->handle, UART_IT_PE);
	__HAL_UART_DISABLE_IT(stm->handle, UART_IT_ERR);
}

static uart_result_t initialize(void *context, uint32_t baud_rate) {
	uart_stm_context_t *stm = context;
	if (stm == NULL || stm->handle == NULL || stm->handle->Instance == NULL || stm->rx_ring == NULL || stm->rx_ring_capacity < 2U || baud_rate == 0U) {
		return UART_RESULT_INVALID_ARGUMENT;
	}
	if (stm->initialized || (stm->handle->gState != HAL_UART_STATE_RESET && stm->handle->gState != HAL_UART_STATE_READY) || (stm->handle->RxState != HAL_UART_STATE_RESET && stm->handle->RxState != HAL_UART_STATE_READY)) {
		return UART_RESULT_BUSY;
	}
	if (!IS_UART_BAUDRATE(baud_rate)) {
		return UART_RESULT_INVALID_ARGUMENT;
	}
	stm->handle->Init.BaudRate = baud_rate;
	stm->handle->Init.WordLength = UART_WORDLENGTH_8B;
	stm->handle->Init.StopBits = UART_STOPBITS_1;
	stm->handle->Init.Parity = UART_PARITY_NONE;
	stm->handle->Init.Mode = UART_MODE_TX_RX;
	stm->handle->Init.HwFlowCtl = UART_HWCONTROL_NONE;
	stm->handle->Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(stm->handle) != HAL_OK) {
		return UART_RESULT_IO_ERROR;
	}
	stm->rx_head = 0U;
	stm->rx_tail = 0U;
	stm->rx_error = UART_RESULT_OK;
	stm->tx_data = NULL;
	stm->tx_size = 0U;
	stm->tx_offset = 0U;
	stm->initialized = true;
	__HAL_UART_CLEAR_OREFLAG(stm->handle);
	if (HAL_UART_Receive_IT(stm->handle, &stm->rx_byte, 1U) != HAL_OK) {
		stm->initialized = false;
		HAL_UART_DeInit(stm->handle);
		return UART_RESULT_IO_ERROR;
	}
	return UART_RESULT_OK;
}

static void abort_transmit(void *context) {
	uart_stm_context_t *stm = context;
	/* This adapter uses IT only, so HAL abort does not wait for a DMA abort. */
	HAL_UART_AbortTransmit(stm->handle);
	stm->tx_data = NULL;
	stm->tx_size = 0U;
	stm->tx_offset = 0U;
}

static uart_result_t shutdown(void *context) {
	uart_stm_context_t *stm = context;
	const uint32_t state = lock_interrupts();
	stm->initialized = false;
	const HAL_StatusTypeDef result = HAL_UART_AbortReceive(stm->handle);
	unlock_interrupts(state);
	if (result != HAL_OK || HAL_UART_DeInit(stm->handle) != HAL_OK) {
		return UART_RESULT_IO_ERROR;
	}
	return UART_RESULT_OK;
}

static uart_result_t receive(void *context, uint8_t *data, size_t capacity, size_t *received_size) {
	uart_stm_context_t *stm = context;
	*received_size = 0U;
	while (*received_size < capacity) {
		/* Keep critical sections short even with a large application buffer. */
		const uint32_t state = lock_interrupts();
		const uart_result_t error = stm->rx_error;
		const bool empty = stm->rx_head == stm->rx_tail;
		if (error == UART_RESULT_OK && !empty) {
			data[*received_size] = stm->rx_ring[stm->rx_tail];
			stm->rx_tail = next_index(stm->rx_tail, stm->rx_ring_capacity);
			(*received_size)++;
		}
		unlock_interrupts(state);
		if (error != UART_RESULT_OK) {
			*received_size = 0U;
			return error;
		}
		if (empty) {
			break;
		}
	}
	return UART_RESULT_OK;
}

static uart_result_t start_transmit_chunk(uart_stm_context_t *stm) {
	const size_t remaining = stm->tx_size - stm->tx_offset;
	const uint16_t chunk = (uint16_t)(remaining > UINT16_MAX ? UINT16_MAX : remaining);
	const HAL_StatusTypeDef result = HAL_UART_Transmit_IT(stm->handle, stm->tx_data + stm->tx_offset, chunk);
	if (result == HAL_BUSY) {
		return UART_RESULT_BUSY;
	}
	if (result != HAL_OK) {
		return UART_RESULT_IO_ERROR;
	}
	stm->tx_offset += chunk;
	return UART_RESULT_OK;
}

static uart_result_t transmit(void *context, const uint8_t *data, size_t size) {
	uart_stm_context_t *stm = context;
	if (stm->tx_data != NULL) {
		return UART_RESULT_BUSY;
	}
	stm->tx_data = data;
	stm->tx_size = size;
	stm->tx_offset = 0U;
	const uart_result_t result = start_transmit_chunk(stm);
	if (result != UART_RESULT_OK) {
		stm->tx_data = NULL;
		stm->tx_size = 0U;
	}
	return result;
}

static uart_result_t transmit_complete(void *context, bool *complete) {
	uart_stm_context_t *stm = context;
	*complete = false;
	if (stm->handle->gState == HAL_UART_STATE_BUSY_TX) {
		return UART_RESULT_OK;
	}
	if (stm->handle->gState != HAL_UART_STATE_READY) {
		return UART_RESULT_IO_ERROR;
	}
	if (stm->tx_offset < stm->tx_size) {
		return start_transmit_chunk(stm);
	}
	/* HAL sets READY in the TC interrupt, after the final stop bit. */
	stm->tx_data = NULL;
	stm->tx_size = 0U;
	stm->tx_offset = 0U;
	*complete = true;
	return UART_RESULT_OK;
}

static uart_result_t discard_receive(void *context) {
	uart_stm_context_t *stm = context;
	const uint32_t state = lock_interrupts();
	HAL_StatusTypeDef result = HAL_UART_AbortReceive(stm->handle);
	stm->rx_head = 0U;
	stm->rx_tail = 0U;
	stm->rx_error = UART_RESULT_OK;
	__HAL_UART_CLEAR_OREFLAG(stm->handle);
	if (result == HAL_OK) {
		result = HAL_UART_Receive_IT(stm->handle, &stm->rx_byte, 1U);
	}
	if (result != HAL_OK) {
		stm->rx_error = UART_RESULT_IO_ERROR;
	}
	unlock_interrupts(state);
	return result == HAL_OK ? UART_RESULT_OK : UART_RESULT_IO_ERROR;
}

void uart_stm_on_receive(uart_stm_context_t *context, UART_HandleTypeDef *handle) {
	if (context == NULL || !context->initialized || context->handle != handle) {
		return;
	}
	/* HAL may call RxCplt before ErrorCallback for the same byte. Do not rearm
	 * here on an error: Receive_IT would clear ErrorCode before HAL inspects it. */
	if (handle->ErrorCode != HAL_UART_ERROR_NONE) {
		uart_stm_on_error(context, handle);
		return;
	}
	if (context->rx_error != UART_RESULT_OK) {
		return;
	}
	const size_t next = next_index(context->rx_head, context->rx_ring_capacity);
	if (next == context->rx_tail) {
		pause_receive(context, UART_RESULT_RX_OVERFLOW);
		return;
	}
	context->rx_ring[context->rx_head] = context->rx_byte;
	context->rx_head = next;
	if (HAL_UART_Receive_IT(handle, &context->rx_byte, 1U) != HAL_OK) {
		pause_receive(context, UART_RESULT_IO_ERROR);
	}
}

void uart_stm_on_error(uart_stm_context_t *context, UART_HandleTypeDef *handle) {
	if (context == NULL || !context->initialized || context->handle != handle) {
		return;
	}
	pause_receive(context, (handle->ErrorCode & HAL_UART_ERROR_ORE) != 0U ? UART_RESULT_RX_OVERFLOW : UART_RESULT_RX_LINE_ERROR);
}

uart_adapter_t uart_stm_create(uart_stm_context_t *context, UART_HandleTypeDef *handle, uint8_t *rx_ring, size_t rx_ring_capacity) {
	if (context == NULL) {
		return (uart_adapter_t){0};
	}
	*context = (uart_stm_context_t){.handle = handle, .rx_ring = rx_ring, .rx_ring_capacity = rx_ring_capacity};
	return (uart_adapter_t){.context = context, .initialize = initialize, .shutdown = shutdown, .receive = receive, .transmit = transmit, .transmit_complete = transmit_complete, .abort_transmit = abort_transmit, .discard_receive = discard_receive};
}
