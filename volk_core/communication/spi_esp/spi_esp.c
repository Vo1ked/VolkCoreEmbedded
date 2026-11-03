#include "volk_core/communication/spi_esp.h"

#include <limits.h>

#include "driver/gpio.h"

static spi_result_t from_esp(esp_err_t result) {
	switch (result) {
	case ESP_OK:
		return SPI_RESULT_OK;
	case ESP_ERR_INVALID_ARG:
		return SPI_RESULT_INVALID_ARGUMENT;
	case ESP_ERR_INVALID_STATE:
	case ESP_ERR_NOT_FOUND:
		return SPI_RESULT_BUSY;
	case ESP_ERR_NO_MEM:
		return SPI_RESULT_NO_MEMORY;
	case ESP_ERR_NOT_SUPPORTED:
		return SPI_RESULT_NOT_SUPPORTED;
	default:
		return SPI_RESULT_IO_ERROR;
	}
}

static spi_result_t initialize(void *context) {
	spi_esp_context_t *esp = context;
	if (esp == NULL || esp->host <= SPI1_HOST 
		|| esp->host >= SOC_SPI_PERIPH_NUM 
		|| !GPIO_IS_VALID_OUTPUT_GPIO(esp->sclk_pin) 
		|| esp->max_transfer_size == 0U 
		|| esp->max_transfer_size > INT_MAX 
		|| esp->max_transfer_size > SIZE_MAX / 8U) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if ((esp->mosi_pin != -1 && !GPIO_IS_VALID_OUTPUT_GPIO(esp->mosi_pin)) 
		|| (esp->miso_pin != -1 && !GPIO_IS_VALID_GPIO(esp->miso_pin)) 
		|| esp->mosi_pin == esp->miso_pin 
		|| esp->sclk_pin == esp->mosi_pin 
		|| esp->sclk_pin == esp->miso_pin) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (esp->initialized) {
		return SPI_RESULT_BUSY;
	}
	const spi_bus_config_t configuration = {
		.mosi_io_num = esp->mosi_pin,
		.miso_io_num = esp->miso_pin,
		.sclk_io_num = esp->sclk_pin,
		.quadwp_io_num = -1,
		.quadhd_io_num = -1,
		.data4_io_num = -1,
		.data5_io_num = -1,
		.data6_io_num = -1,
		.data7_io_num = -1,
		.max_transfer_sz = (int)esp->max_transfer_size,
	};
	const spi_result_t result = from_esp(spi_bus_initialize(esp->host, &configuration, SPI_DMA_CH_AUTO));
	if (result == SPI_RESULT_OK) {
		esp->initialized = true;
	}
	return result;
}

static spi_result_t shutdown(void *context) {
	spi_esp_context_t *esp = context;
	const spi_result_t result = from_esp(spi_bus_free(esp->host));
	if (result == SPI_RESULT_OK) {
		esp->initialized = false;
	}
	return result;
}

static spi_result_t add_device(void *context, const spi_device_setup_t *setup, void **device_handle) {
	spi_esp_context_t *esp = context;
	if (!GPIO_IS_VALID_OUTPUT_GPIO(setup->cs_pin) || setup->cs_pin == esp->mosi_pin || setup->cs_pin == esp->miso_pin || setup->cs_pin == esp->sclk_pin || setup->clock_speed_hz > INT_MAX) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	const spi_device_interface_config_t configuration = {
		.mode = (uint8_t)setup->mode,
		.clock_speed_hz = (int)setup->clock_speed_hz,
		.spics_io_num = setup->cs_pin,
		.flags = setup->bit_order == SPI_BIT_ORDER_LSB_FIRST ? SPI_DEVICE_BIT_LSBFIRST : 0U,
		.queue_size = 1,
	};
	spi_device_handle_t handle = NULL;
	const spi_result_t result = from_esp(spi_bus_add_device(esp->host, &configuration, &handle));
	if (result == SPI_RESULT_OK) {
		*device_handle = handle;
	}
	return result;
}

static spi_result_t remove_device(void *context, void *device_handle) {
	(void)context;
	return from_esp(spi_bus_remove_device((spi_device_handle_t)device_handle));
}

static spi_result_t transfer(void *context, void *device_handle, const uint8_t *tx_data, uint8_t *rx_data, size_t size) {
	spi_esp_context_t *esp = context;
	if (size > esp->max_transfer_size || size > SIZE_MAX / 8U || (tx_data != NULL && esp->mosi_pin < 0) || (rx_data != NULL && esp->miso_pin < 0)) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	spi_transaction_t transaction = {.length = size * 8U, .rxlength = rx_data != NULL ? size * 8U : 0U, .tx_buffer = tx_data, .rx_buffer = rx_data};
	/* Blocking transmit drains the transaction before returning, so its stack
	 * descriptor and caller buffers are never left in the driver's queue. */
	const spi_result_t result = from_esp(spi_device_transmit((spi_device_handle_t)device_handle, &transaction));
#if defined(SPI_TRANS_DMA_RX_FAIL) && defined(SPI_TRANS_DMA_TX_FAIL)
	if (result == SPI_RESULT_OK && (transaction.flags & (SPI_TRANS_DMA_RX_FAIL | SPI_TRANS_DMA_TX_FAIL)) != 0U) {
		return SPI_RESULT_IO_ERROR;
	}
#endif
	return result;
}

spi_adapter_t spi_esp_create(spi_esp_context_t *context, spi_host_device_t host, int mosi_pin, int miso_pin, int sclk_pin) {
	if (context == NULL || context->initialized) {
		return (spi_adapter_t){0};
	}
	*context = (spi_esp_context_t){.host = host, .mosi_pin = mosi_pin, .miso_pin = miso_pin, .sclk_pin = sclk_pin, .max_transfer_size = 4092U};
	return (spi_adapter_t){
		.context = context, 
		.platform = SPI_PLATFORM_ESP32, 
		.initialize = initialize, 
		.shutdown = shutdown, 
		.add_device = add_device, 
		.remove_device = remove_device, 
		.transfer = transfer};
}
