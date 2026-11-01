#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "volk_core/system/logger.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum spi_platform_t { SPI_PLATFORM_UNSPECIFIED = 0, SPI_PLATFORM_ESP32 } spi_platform_t;
typedef enum spi_result_t { 
	SPI_RESULT_OK = 0,
	SPI_RESULT_INVALID_ARGUMENT, 
	SPI_RESULT_NOT_INITIALIZED, 
	SPI_RESULT_BUSY, 
	SPI_RESULT_NO_MEMORY, 
	SPI_RESULT_NOT_SUPPORTED, 
	SPI_RESULT_IO_ERROR 
} spi_result_t;
typedef enum spi_mode_t { SPI_MODE_0 = 0, SPI_MODE_1, SPI_MODE_2, SPI_MODE_3 } spi_mode_t;
typedef enum spi_bit_order_t { SPI_BIT_ORDER_MSB_FIRST = 0, SPI_BIT_ORDER_LSB_FIRST } spi_bit_order_t;

typedef struct spi_device_setup_t {
	int cs_pin;				 /* Required, >= 0; hardware-controlled active-low chip select. */
	uint32_t clock_speed_hz; /* Required, > 0; adapter validates hardware limits. */
	spi_mode_t mode;
	spi_bit_order_t bit_order;
} spi_device_setup_t;

/* Synchronous operations. A successful add_device returns a non-NULL opaque
 * handle, owned until remove_device succeeds. Failed lifecycle operations
 * preserve existing resources; initialize and add_device clean up on failure. */
typedef struct spi_adapter_t {
	void *context;
	spi_platform_t platform;
	spi_result_t (*initialize)(void *context);
	spi_result_t (*shutdown)(void *context);
	spi_result_t (*add_device)(void *context, const spi_device_setup_t *setup, void **device_handle);
	spi_result_t (*remove_device)(void *context, void *device_handle);
	/* Exactly size bytes clocked with CS held active. Either buffer may be NULL,
	 * but not both. Both non-NULL means simultaneous full-duplex exchange.
	 * With TX NULL, MOSI data is unspecified. Buffers are released on return,
	 * including errors; RX may be partially changed on failure. */
	spi_result_t (*transfer)(void *context, void *device_handle, const uint8_t *tx_data, uint8_t *rx_data, size_t size);
} spi_adapter_t;

typedef struct spi_setup_t {
	spi_platform_t platform; /* Must match adapter.platform. */
	spi_adapter_t adapter;
	logger_t *logger; /* Optional; initialize first and keep alive until deinit. */
	bool enable_logs;
} spi_setup_t;

/* Zero-initialize bus, devices and adapter context. One owner task uses the
 * bus and all its devices; busy guards reentry, not cross-task access. Do not
 * copy initialized objects or modify their fields. Storage must outlive use. */
typedef struct spi_t {
	spi_setup_t setup;
	size_t device_count;
	bool initialized;
	bool busy;
} spi_t;

/* ESP-IDF reserves the struct tag spi_device_t for its opaque driver handle. */
typedef struct spi_bus_device_t {
	spi_t *bus;
	void *handle;
	spi_device_setup_t setup;
} spi_bus_device_t;

/* Defaults: platform from adapter, logs enabled if logger set. */
spi_setup_t spi_default_configuration(spi_adapter_t adapter);
/* Defaults: mode 0, MSB first. */
spi_device_setup_t spi_default_device_configuration(int cs_pin, uint32_t clock_speed_hz);
spi_result_t spi_init(spi_t *bus, const spi_setup_t *setup);
/* Remove every device before deinit; otherwise returns BUSY. */
spi_result_t spi_deinit(spi_t *bus);
spi_result_t spi_add_device(spi_t *bus, spi_bus_device_t *device, const spi_device_setup_t *setup);
spi_result_t spi_remove_device(spi_bus_device_t *device);
spi_result_t spi_send(spi_bus_device_t *device, const uint8_t *data, size_t size);
/* Clocks size bytes; use send_receive with dummy TX bytes for defined MOSI. */
spi_result_t spi_receive(spi_bus_device_t *device, uint8_t *data, size_t size);
/* Simultaneous TX/RX, each size bytes, not sequential write then read.
 * Both buffers must be nonempty and must not overlap. Every call toggles CS;
 * put command, address and dummy bytes in one TX buffer to keep CS active. */
spi_result_t spi_send_receive(spi_bus_device_t *device, const uint8_t *tx_data, uint8_t *rx_data, size_t size);
const char *spi_result_text(spi_result_t result);

#ifdef __cplusplus
}
#endif
