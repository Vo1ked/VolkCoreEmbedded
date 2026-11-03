#include "volk_core/communication/spi.h"

#include <stdio.h>

static const char *const log_tag = "spi";

static bool logs_enabled(const spi_setup_t *setup) { return setup->enable_logs && setup->logger != NULL; }

static void log_message(const spi_setup_t *setup, const char *message) {
	if (logs_enabled(setup)) {
		logger_log(setup->logger, log_tag, message);
	}
}

const char *spi_result_text(spi_result_t result) {
	switch (result) {
	case SPI_RESULT_OK:
		return "success";
	case SPI_RESULT_INVALID_ARGUMENT:
		return "invalid argument";
	case SPI_RESULT_NOT_INITIALIZED:
		return "not initialized";
	case SPI_RESULT_BUSY:
		return "busy";
	case SPI_RESULT_NO_MEMORY:
		return "out of memory";
	case SPI_RESULT_NOT_SUPPORTED:
		return "not supported";
	case SPI_RESULT_IO_ERROR:
		return "adapter I/O error";
	default:
		return "unknown error";
	}
}

static void log_failure(const spi_setup_t *setup, const char *operation, spi_result_t result) {
	if (result == SPI_RESULT_OK || !logs_enabled(setup)) {
		return;
	}
	char message[128];
	snprintf(message, sizeof(message), "%s: %s", operation, spi_result_text(result));
	logger_error(setup->logger, log_tag, message);
}

static void log_bytes(const spi_bus_device_t *device, const char *direction, const uint8_t *data, size_t size) {
	if (data == NULL || !logs_enabled(&device->bus->setup)) {
		return;
	}
	for (size_t offset = 0U; offset < size;) {
		char message[160];
		const size_t count = size - offset > 16U ? 16U : size - offset;
		size_t used = (size_t)snprintf(message, sizeof(message), "%s cs=%d bytes=%zu offset=%zu:", direction, device->setup.cs_pin, size, offset);
		for (size_t index = 0U; index < count; index++) {
			used += (size_t)snprintf(message + used, sizeof(message) - used, " %02X", (unsigned int)data[offset + index]);
		}
		log_message(&device->bus->setup, message);
		offset += count;
	}
}

static spi_result_t bus_status(const spi_t *bus) {
	if (bus == NULL) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (!bus->initialized) {
		return SPI_RESULT_NOT_INITIALIZED;
	}
	return bus->busy ? SPI_RESULT_BUSY : SPI_RESULT_OK;
}

spi_setup_t spi_default_configuration(spi_adapter_t adapter) { return (spi_setup_t){.platform = adapter.platform, .adapter = adapter, .enable_logs = true}; }

spi_device_setup_t spi_default_device_configuration(int cs_pin, uint32_t clock_speed_hz) { return (spi_device_setup_t){.cs_pin = cs_pin, .clock_speed_hz = clock_speed_hz, .mode = SPI_MODE_0, .bit_order = SPI_BIT_ORDER_MSB_FIRST}; }

spi_result_t spi_init(spi_t *bus, const spi_setup_t *setup) {
	if (bus == NULL || setup == NULL) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (bus->initialized || bus->busy) {
		return SPI_RESULT_BUSY;
	}
	const spi_adapter_t *adapter = &setup->adapter;
	if (setup->platform == SPI_PLATFORM_UNSPECIFIED || setup->platform != adapter->platform || adapter->initialize == NULL || adapter->shutdown == NULL || adapter->add_device == NULL || adapter->remove_device == NULL || adapter->transfer == NULL) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	const spi_setup_t configuration = *setup;
	bus->busy = true;
	const spi_result_t result = adapter->initialize(adapter->context);
	if (result == SPI_RESULT_OK) {
		*bus = (spi_t){.setup = configuration, .initialized = true, .busy = true};
		log_message(&bus->setup, "Initialized");
	} else {
		log_failure(&configuration, "Initialization failed", result);
	}
	bus->busy = false;
	return result;
}

spi_result_t spi_deinit(spi_t *bus) {
	spi_result_t result = bus_status(bus);
	if (result != SPI_RESULT_OK) {
		return result;
	}
	if (bus->device_count != 0U) {
		return SPI_RESULT_BUSY;
	}
	bus->busy = true;
	result = bus->setup.adapter.shutdown(bus->setup.adapter.context);
	if (result == SPI_RESULT_OK) {
		log_message(&bus->setup, "Deinitialized");
		*bus = (spi_t){0};
	} else {
		log_failure(&bus->setup, "Shutdown failed", result);
		bus->busy = false;
	}
	return result;
}

spi_result_t spi_add_device(spi_t *bus, spi_bus_device_t *device, const spi_device_setup_t *setup) {
	spi_result_t result = bus_status(bus);
	if (result != SPI_RESULT_OK) {
		return result;
	}
	if (device == NULL || setup == NULL || setup->cs_pin < 0 || setup->clock_speed_hz == 0U || setup->mode < SPI_MODE_0 || setup->mode > SPI_MODE_3 || (setup->bit_order != SPI_BIT_ORDER_MSB_FIRST && setup->bit_order != SPI_BIT_ORDER_LSB_FIRST)) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (device->bus != NULL || device->handle != NULL) {
		return SPI_RESULT_BUSY;
	}
	const spi_device_setup_t configuration = *setup;
	bus->busy = true;
	void *handle = NULL;
	result = bus->setup.adapter.add_device(bus->setup.adapter.context, &configuration, &handle);
	if (result == SPI_RESULT_OK) {
		*device = (spi_bus_device_t){.bus = bus, .handle = handle, .setup = configuration};
		bus->device_count++;
	} else {
		log_failure(&bus->setup, "Add device failed", result);
	}
	bus->busy = false;
	return result;
}

spi_result_t spi_remove_device(spi_bus_device_t *device) {
	if (device == NULL) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (device->bus == NULL || device->handle == NULL) {
		return SPI_RESULT_NOT_INITIALIZED;
	}
	spi_t *bus = device->bus;
	spi_result_t result = bus_status(bus);
	if (result != SPI_RESULT_OK) {
		return result;
	}
	bus->busy = true;
	result = bus->setup.adapter.remove_device(bus->setup.adapter.context, device->handle);
	if (result == SPI_RESULT_OK) {
		bus->device_count--;
		*device = (spi_bus_device_t){0};
	} else {
		log_failure(&bus->setup, "Remove device failed", result);
	}
	bus->busy = false;
	return result;
}

static spi_result_t transfer(spi_bus_device_t *device, const uint8_t *tx_data, uint8_t *rx_data, size_t size) {
	if (device == NULL) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (device->bus == NULL || device->handle == NULL) {
		return SPI_RESULT_NOT_INITIALIZED;
	}
	spi_t *bus = device->bus;
	spi_result_t result = bus_status(bus);
	if (result != SPI_RESULT_OK) {
		return result;
	}
	if (size == 0U || (tx_data == NULL && rx_data == NULL)) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (tx_data != NULL && rx_data != NULL) {
		const uintptr_t tx = (uintptr_t)tx_data;
		const uintptr_t rx = (uintptr_t)rx_data;
		if (tx <= rx ? rx - tx < size : tx - rx < size) {
			return SPI_RESULT_INVALID_ARGUMENT;
		}
	}
	bus->busy = true;
	result = bus->setup.adapter.transfer(bus->setup.adapter.context, device->handle, tx_data, rx_data, size);
	if (result == SPI_RESULT_OK) {
		log_bytes(device, "TX", tx_data, size);
		log_bytes(device, "RX", rx_data, size);
	} else if (logs_enabled(&bus->setup)) {
		char operation[80];
		snprintf(operation, sizeof(operation), "Transfer cs=%d bytes=%zu failed", device->setup.cs_pin, size);
		log_failure(&bus->setup, operation, result);
	}
	bus->busy = false;
	return result;
}

spi_result_t spi_send(spi_bus_device_t *device, const uint8_t *data, size_t size) { return transfer(device, data, NULL, size); }

spi_result_t spi_receive(spi_bus_device_t *device, uint8_t *data, size_t size) { return transfer(device, NULL, data, size); }

spi_result_t spi_send_receive(spi_bus_device_t *device, const uint8_t *tx_data, uint8_t *rx_data, size_t size) {
	if (tx_data == NULL || rx_data == NULL) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	return transfer(device, tx_data, rx_data, size);
}
