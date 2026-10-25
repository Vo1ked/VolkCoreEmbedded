#include "volk_core/communication/i2c.h"

#include <stdio.h>

static const char *const log_tag = "i2c";

static bool logs_enabled(const i2c_setup_t *setup) { return setup->enable_logs && setup->logger != NULL; }

static void log_message(const i2c_setup_t *setup, const char *message) {
	if (logs_enabled(setup)) {
		logger_log(setup->logger, log_tag, message);
	}
}

const char *i2c_result_text(i2c_result_t result) {
	switch (result) {
	case I2C_RESULT_OK:
		return "success";
	case I2C_RESULT_INVALID_ARGUMENT:
		return "invalid argument";
	case I2C_RESULT_NOT_INITIALIZED:
		return "not initialized";
	case I2C_RESULT_BUSY:
		return "busy";
	case I2C_RESULT_NO_MEMORY:
		return "out of memory";
	case I2C_RESULT_NOT_FOUND:
		return "device not found";
	case I2C_RESULT_NACK:
		return "NACK received";
	case I2C_RESULT_TIMEOUT:
		return "timeout";
	case I2C_RESULT_IO_ERROR:
		return "adapter I/O error";
	default:
		return "unknown error";
	}
}

static void log_failure(const i2c_setup_t *setup, const char *operation, i2c_result_t result) {
	if (result == I2C_RESULT_OK || !logs_enabled(setup)) {
		return;
	}
	char message[128];
	snprintf(message, sizeof(message), "%s: %s", operation, i2c_result_text(result));
	logger_error(setup->logger, log_tag, message);
}

static void log_bytes(const i2c_device_t *device, const char *direction, const uint8_t *data, size_t size) {
	if (!logs_enabled(&device->bus->setup)) {
		return;
	}
	/* Fixed stack space; every byte is logged, including large transfers. */
	for (size_t offset = 0U; offset < size;) {
		char message[160];
		const size_t count = size - offset > 16U ? 16U : size - offset;
		size_t used = (size_t)snprintf(message, sizeof(message), "%s addr=0x%02X bytes=%zu offset=%zu:", direction, (unsigned int)device->setup.address, size, offset);
		for (size_t index = 0U; index < count; index++) {
			used += (size_t)snprintf(message + used, sizeof(message) - used, " %02X", (unsigned int)data[offset + index]);
		}
		log_message(&device->bus->setup, message);
		offset += count;
	}
}

static bool valid_address(uint8_t address) { return address >= 0x08U && address <= 0x77U; }

static i2c_result_t bus_status(const i2c_t *bus) {
	if (bus == NULL) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	if (!bus->initialized) {
		return I2C_RESULT_NOT_INITIALIZED;
	}
	return bus->busy ? I2C_RESULT_BUSY : I2C_RESULT_OK;
}

i2c_setup_t i2c_default_configuration(i2c_adapter_t adapter) { 
	return (i2c_setup_t){
		.platform = adapter.platform, 
		.adapter = adapter, 
		.timeout_ms = 100, 
		.enable_logs = true}; }

i2c_result_t i2c_init(i2c_t *bus, const i2c_setup_t *setup) {
	if (bus == NULL || setup == NULL) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	if (bus->initialized || bus->busy) {
		return I2C_RESULT_BUSY;
	}
	const i2c_adapter_t *adapter = &setup->adapter;
	if (setup->platform != I2C_PLATFORM_ESP32 
		|| setup->platform != adapter->platform 
		|| setup->timeout_ms <= 0 
		|| adapter->initialize == NULL 
		|| adapter->shutdown == NULL 
		|| adapter->add_device == NULL 
		|| adapter->remove_device == NULL 
		|| adapter->probe == NULL 
		|| adapter->transfer == NULL) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	const i2c_setup_t configuration = *setup;
	bus->busy = true;
	const i2c_result_t result = adapter->initialize(adapter->context);
	if (result == I2C_RESULT_OK) {
		*bus = (i2c_t){.setup = configuration, .initialized = true, .busy = true};
		log_message(&bus->setup, "Initialized");
	} else {
		log_failure(&configuration, "Initialization failed", result);
	}
	bus->busy = false;
	return result;
}

i2c_result_t i2c_deinit(i2c_t *bus) {
	i2c_result_t result = bus_status(bus);
	if (result != I2C_RESULT_OK) {
		return result;
	}
	if (bus->device_count != 0U) {
		return I2C_RESULT_BUSY;
	}
	bus->busy = true;
	result = bus->setup.adapter.shutdown(bus->setup.adapter.context);
	if (result == I2C_RESULT_OK) {
		log_message(&bus->setup, "Deinitialized");
		*bus = (i2c_t){0};
	} else {
		log_failure(&bus->setup, "Shutdown failed", result);
		bus->busy = false;
	}
	return result;
}

i2c_result_t i2c_add_device(i2c_t *bus, i2c_device_t *device, const i2c_device_setup_t *setup) {
	i2c_result_t result = bus_status(bus);
	if (result != I2C_RESULT_OK) {
		return result;
	}
	if (device == NULL || setup == NULL || !valid_address(setup->address) || setup->clock_speed_hz == 0U || setup->clock_speed_hz > 400000U) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	if (device->bus != NULL || device->handle != NULL) {
		return I2C_RESULT_BUSY;
	}
	bus->busy = true;
	void *handle = NULL;
	result = bus->setup.adapter.add_device(bus->setup.adapter.context, setup->address, setup->clock_speed_hz, &handle);
	if (result == I2C_RESULT_OK) {
		*device = (i2c_device_t){.bus = bus, .handle = handle, .setup = *setup};
		bus->device_count++;
	} else {
		log_failure(&bus->setup, "Add device failed", result);
	}
	bus->busy = false;
	return result;
}

i2c_result_t i2c_remove_device(i2c_device_t *device) {
	if (device == NULL) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	if (device->bus == NULL || device->handle == NULL) {
		return I2C_RESULT_NOT_INITIALIZED;
	}
	i2c_t *bus = device->bus;
	i2c_result_t result = bus_status(bus);
	if (result != I2C_RESULT_OK) {
		return result;
	}
	bus->busy = true;
	result = bus->setup.adapter.remove_device(bus->setup.adapter.context, device->handle);
	if (result == I2C_RESULT_OK) {
		bus->device_count--;
		*device = (i2c_device_t){0};
	} else {
		log_failure(&bus->setup, "Remove device failed", result);
	}
	bus->busy = false;
	return result;
}

i2c_result_t i2c_probe(i2c_t *bus, uint8_t address) {
	i2c_result_t result = bus_status(bus);
	if (result != I2C_RESULT_OK) {
		return result;
	}
	if (!valid_address(address)) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	bus->busy = true;
	result = bus->setup.adapter.probe(bus->setup.adapter.context, address, bus->setup.timeout_ms);
	if (result != I2C_RESULT_NOT_FOUND) {
		log_failure(&bus->setup, "Probe failed", result);
	}
	bus->busy = false;
	return result;
}

static i2c_result_t transfer(i2c_device_t *device, const uint8_t *tx_data, size_t tx_size, uint8_t *rx_data, size_t rx_size) {
	if (device == NULL) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	if (device->bus == NULL || device->handle == NULL) {
		return I2C_RESULT_NOT_INITIALIZED;
	}
	i2c_t *bus = device->bus;
	i2c_result_t result = bus_status(bus);
	if (result != I2C_RESULT_OK) {
		return result;
	}
	if ((tx_size > 0U && tx_data == NULL) || (rx_size > 0U && rx_data == NULL) || (tx_size == 0U && rx_size == 0U)) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	if (tx_size > 0U && rx_size > 0U) {
		const uintptr_t tx = (uintptr_t)tx_data;
		const uintptr_t rx = (uintptr_t)rx_data;
		if (tx <= rx ? rx - tx < tx_size : tx - rx < rx_size) {
			return I2C_RESULT_INVALID_ARGUMENT;
		}
	}
	bus->busy = true;
	result = bus->setup.adapter.transfer(bus->setup.adapter.context, device->handle, tx_data, tx_size, rx_data, rx_size, bus->setup.timeout_ms);
	if (result == I2C_RESULT_OK) {
		log_bytes(device, "TX", tx_data, tx_size);
		log_bytes(device, "RX", rx_data, rx_size);
	} else if (logs_enabled(&bus->setup)) {
		char operation[80];
		snprintf(operation, sizeof(operation), "Transfer addr=0x%02X TX=%zu RX=%zu failed", (unsigned int)device->setup.address, tx_size, rx_size);
		log_failure(&bus->setup, operation, result);
	}
	bus->busy = false;
	return result;
}

i2c_result_t i2c_send(i2c_device_t *device, const uint8_t *data, size_t size) { return transfer(device, data, size, NULL, 0U); }

i2c_result_t i2c_receive(i2c_device_t *device, uint8_t *data, size_t size) { return transfer(device, NULL, 0U, data, size); }

i2c_result_t i2c_send_receive(i2c_device_t *device, const uint8_t *tx_data, size_t tx_size, uint8_t *rx_data, size_t rx_size) {
	if (tx_size == 0U || rx_size == 0U) {
		return I2C_RESULT_INVALID_ARGUMENT;
	}
	return transfer(device, tx_data, tx_size, rx_data, rx_size);
}
