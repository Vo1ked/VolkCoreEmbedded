#include "volk_core/communication/spi_esp.h"
#include "volk_core/system/log_sender_esp.h"

#include <string.h>

static logger_t logger;
static spi_t bus;
static spi_esp_context_t hardware;
static spi_bus_device_t loopback;

void app_main(void) {
	const logger_config_t logger_configuration = {.log_sender = log_sender_esp_create(), .enable_logs = true, .log_level = LOGGER_LOG_LEVEL_LOG};
	if (!logger_init(&logger, &logger_configuration) || !logger_add_log_tag(&logger, "spi") || !logger_add_log_tag(&logger, "spi_example")) {
		return;
	}
	spi_setup_t configuration = spi_default_configuration(spi_esp_create(&hardware, SPI2_HOST, 11, 13, 12));
	configuration.logger = &logger;
	if (spi_init(&bus, &configuration) != SPI_RESULT_OK) {
		return;
	}
	const spi_device_setup_t device_configuration = spi_default_device_configuration(10, 1000000U);
	if (spi_add_device(&bus, &loopback, &device_configuration) == SPI_RESULT_OK) {
		/* Connect MOSI GPIO11 to MISO GPIO13 on ESP32-S3 before running. */
		const uint8_t tx[] = {0x00, 0xFF, 0x55, 0xAA, 0x12, 0x34, 0x56};
		uint8_t rx[sizeof(tx)] = {0};
		if (spi_send_receive(&loopback, tx, rx, sizeof(tx)) == SPI_RESULT_OK) {
			if (memcmp(tx, rx, sizeof(tx)) == 0) {
				logger_log(&logger, "spi_example", "Loopback passed");
			} else {
				logger_error(&logger, "spi_example", "Loopback mismatch: check the MOSI-MISO jumper");
			}
		}
		if (spi_remove_device(&loopback) != SPI_RESULT_OK) {
			return;
		}
	}
	spi_deinit(&bus);
}
