#pragma once

#include "driver/spi_master.h"
#include "volk_core/communication/spi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct spi_esp_context_t {
	spi_host_device_t host;
	int mosi_pin; /* -1 if unused. */
	int miso_pin; /* -1 if unused; at least one data pin is required. */
	int sclk_pin;
	size_t max_transfer_size; /* Default 4092 bytes; set before spi_init. */
	bool initialized;
} spi_esp_context_t;

/* Create once on a zero-initialized context, before spi_init. Owns a dedicated
 * general-purpose SPI host (not SPI1/flash); no direct driver calls on it.
 * Uses automatic DMA allocation and blocks until each transaction completes.
 * There is no transfer deadline. Context must outlive the bus. */
spi_adapter_t spi_esp_create(spi_esp_context_t *context, spi_host_device_t host, int mosi_pin, int miso_pin, int sclk_pin);

#ifdef __cplusplus
}
#endif
