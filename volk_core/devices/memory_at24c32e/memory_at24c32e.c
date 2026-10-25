#include "volk_core/devices/memory_at24c32e.h"
#include <string.h>
static i2c_result_t report(memory_at24c32e_t *memory, i2c_result_t result) {
	if (memory && memory->configuration.enable_logs && memory->configuration.logger && result != I2C_RESULT_OK)
		logger_error(memory->configuration.logger, "memory_at24c32e", i2c_result_text(result));
	return result;
}
i2c_result_t memory_at24c32e_init(memory_at24c32e_t *memory, const memory_at24c32e_config_t *config) {
	if (!memory || !config || !config->bus || !config->delay_ms || config->address < 0x50 || config->address > 0x57)
		return I2C_RESULT_INVALID_ARGUMENT;
	if (memory->initialized)
		return I2C_RESULT_BUSY;
	memory->configuration = *config;
	if (config->use_write_protect) {
		const gpio_settings_t gpio_settings = {.adapter = config->write_protect_adapter,
											   .direction = GPIO_DIRECTION_OUTPUT,
											   .pull = GPIO_PULL_NONE};
		if (!gpio_init(&memory->write_protect, &gpio_settings) || !gpio_write(&memory->write_protect, true))
			return report(memory, I2C_RESULT_IO_ERROR);
	}
	const i2c_device_setup_t device_setup = {.address = config->address,
											 .clock_speed_hz = 100000};
	i2c_result_t result = i2c_add_device(config->bus, &memory->device, &device_setup);
	memory->initialized = result == I2C_RESULT_OK;
	return report(memory, result);
}
i2c_result_t memory_at24c32e_deinit(memory_at24c32e_t *memory) {
	if (!memory || !memory->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	i2c_result_t result = i2c_remove_device(&memory->device);
	if (result == I2C_RESULT_OK)
		memory->initialized = false;
	return report(memory, result);
}
i2c_result_t memory_at24c32e_read(memory_at24c32e_t *memory, uint16_t address, uint8_t *data, size_t size) {
	if (!memory || !memory->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	if (!data || !size || address >= 4096 || size > 4096U - address)
		return I2C_RESULT_INVALID_ARGUMENT;
	const uint8_t address_bytes[] = {(uint8_t)(address >> 8), (uint8_t)address};
	return report(memory, i2c_send_receive(&memory->device, address_bytes, 2, data, size));
}
i2c_result_t memory_at24c32e_write(memory_at24c32e_t *memory, uint16_t address, const uint8_t *data, size_t size) {
	if (!memory || !memory->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	if (!data || !size || address >= 4096 || size > 4096U - address)
		return I2C_RESULT_INVALID_ARGUMENT;
	if (memory->configuration.use_write_protect && !gpio_write(&memory->write_protect, false))
		return report(memory, I2C_RESULT_IO_ERROR);
	i2c_result_t result = I2C_RESULT_OK;
	while (size && result == I2C_RESULT_OK) {
		size_t chunk_size = 32U - address % 32U;
		if (chunk_size > size)
			chunk_size = size;
		uint8_t packet[34] = {(uint8_t)(address >> 8), (uint8_t)address};
		memcpy(packet + 2, data, chunk_size);
		result = i2c_send(&memory->device, packet, chunk_size + 2);
		/* A failed transfer can still have triggered a partial page write. */
		memory->configuration.delay_ms(memory->configuration.delay_context, 5);
		if (result == I2C_RESULT_OK)
			result = i2c_probe(memory->configuration.bus, memory->configuration.address);
		address += (uint16_t)chunk_size;
		data += chunk_size;
		size -= chunk_size;
	}
	if (memory->configuration.use_write_protect && !gpio_write(&memory->write_protect, true))
		result = I2C_RESULT_IO_ERROR;
	return report(memory, result);
}
