#include "volk_core/communication/i2c_esp.h"

#include "driver/gpio.h"

static i2c_result_t from_esp(esp_err_t result) {
	switch (result) {
	case ESP_OK:
		return I2C_RESULT_OK;
	case ESP_ERR_INVALID_ARG:
		return I2C_RESULT_INVALID_ARGUMENT;
	case ESP_ERR_INVALID_STATE:
		return I2C_RESULT_BUSY;
	case ESP_ERR_NO_MEM:
		return I2C_RESULT_NO_MEMORY;
	case ESP_ERR_NOT_FOUND:
		return I2C_RESULT_NOT_FOUND;
	case ESP_ERR_INVALID_RESPONSE:
		return I2C_RESULT_NACK;
	case ESP_ERR_TIMEOUT:
		return I2C_RESULT_TIMEOUT;
	default:
		return I2C_RESULT_IO_ERROR;
	}
}

static i2c_result_t initialize(void *context) {
	i2c_esp_context_t *esp = context;
	if (esp == NULL || esp->port < 0 
		|| esp->port >= (int)SOC_HP_I2C_NUM 
		|| !GPIO_IS_VALID_OUTPUT_GPIO(esp->sda_pin) 
		|| !GPIO_IS_VALID_OUTPUT_GPIO(esp->scl_pin) 
		|| esp->sda_pin == esp->scl_pin) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	if (esp->bus_handle != NULL) {
		return I2C_RESULT_BUSY;
	}
	const i2c_master_bus_config_t configuration = {
		.i2c_port = esp->port,
		.sda_io_num = (gpio_num_t)esp->sda_pin,
		.scl_io_num = (gpio_num_t)esp->scl_pin,
		.clk_source = I2C_CLK_SRC_DEFAULT,
		.glitch_ignore_cnt = esp->glitch_ignore_count,
		.flags.enable_internal_pullup = esp->enable_internal_pullup,
	};
	const esp_err_t result = i2c_new_master_bus(&configuration, &esp->bus_handle);
	/* No available hardware port is different from a missing slave address. */
	return result == ESP_ERR_NOT_FOUND ? I2C_RESULT_BUSY : from_esp(result);
}

static i2c_result_t shutdown(void *context) {
	i2c_esp_context_t *esp = context;
	const i2c_result_t result = from_esp(i2c_del_master_bus(esp->bus_handle));
	if (result == I2C_RESULT_OK) {
		esp->bus_handle = NULL;
	}
	return result;
}

static i2c_result_t add_device(void *context, uint8_t address, uint32_t clock_speed_hz, void **device_handle) {
	i2c_esp_context_t *esp = context;
	const i2c_device_config_t configuration = {.dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = address, .scl_speed_hz = clock_speed_hz};
	i2c_master_dev_handle_t handle = NULL;
	const i2c_result_t result = from_esp(i2c_master_bus_add_device(esp->bus_handle, &configuration, &handle));
	if (result == I2C_RESULT_OK) {
		*device_handle = handle;
	}
	return result;
}

static i2c_result_t remove_device(void *context, void *device_handle) {
	(void)context;
	return from_esp(i2c_master_bus_rm_device((i2c_master_dev_handle_t)device_handle));
}

static i2c_result_t probe(void *context, uint8_t address, int timeout_ms) {
	i2c_esp_context_t *esp = context;
	return from_esp(i2c_master_probe(esp->bus_handle, address, timeout_ms));
}

static i2c_result_t transfer(void *context, void *device_handle, const uint8_t *tx_data, size_t tx_size, uint8_t *rx_data, size_t rx_size, int timeout_ms) {
	(void)context;
	i2c_master_dev_handle_t handle = (i2c_master_dev_handle_t)device_handle;
	if (tx_size > 0U && rx_size > 0U) {
		return from_esp(i2c_master_transmit_receive(handle, tx_data, tx_size, rx_data, rx_size, timeout_ms));
	}
	if (tx_size > 0U) {
		return from_esp(i2c_master_transmit(handle, tx_data, tx_size, timeout_ms));
	}
	return from_esp(i2c_master_receive(handle, rx_data, rx_size, timeout_ms));
}

i2c_adapter_t i2c_esp_create(i2c_esp_context_t *context, i2c_port_num_t port, int sda_pin, int scl_pin) {
	if (context == NULL || context->bus_handle != NULL) {
		return (i2c_adapter_t){0};
	}
	*context = (i2c_esp_context_t){.port = port, .sda_pin = sda_pin, .scl_pin = scl_pin, .glitch_ignore_count = 7U};
	return (i2c_adapter_t){.context = context, .platform = I2C_PLATFORM_ESP32, .initialize = initialize, .shutdown = shutdown, .add_device = add_device, .remove_device = remove_device, .probe = probe, .transfer = transfer};
}
