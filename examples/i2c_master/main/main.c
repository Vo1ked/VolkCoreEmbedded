#include "volk_core/communication/i2c_esp.h"
#include "volk_core/system/log_sender_esp.h"

static logger_t logger;
static i2c_t bus;
static i2c_esp_context_t hardware;
static i2c_device_t rtc;

void app_main(void) {
	const logger_config_t logger_configuration = {.log_sender = log_sender_esp_create(), .enable_logs = true, .log_level = LOGGER_LOG_LEVEL_LOG};
	if (!logger_init(&logger, &logger_configuration) || !logger_add_log_tag(&logger, "i2c") || !logger_add_log_tag(&logger, "i2c_example")) {
		return;
	}
	const i2c_setup_t configuration = {
		.platform = I2C_PLATFORM_ESP32,
		.adapter = i2c_esp_create(&hardware, I2C_NUM_0, 8, 9),
		.timeout_ms = 100,
		.logger = &logger,
		.enable_logs = true,
	};
	if (i2c_init(&bus, &configuration) != I2C_RESULT_OK) {
		return;
	}
	i2c_result_t result = i2c_probe(&bus, 0x68);
	if (result == I2C_RESULT_NOT_FOUND) {
		logger_warning(&logger, "i2c_example", "RTC at address 0x68 not found");
	}
	const i2c_device_setup_t rtc_configuration = {.address = 0x68, .clock_speed_hz = 100000U};
	if (result == I2C_RESULT_OK) {
		result = i2c_add_device(&bus, &rtc, &rtc_configuration);
		if (result == I2C_RESULT_OK) {
			const uint8_t register_address = 0x00;
			uint8_t time_registers[3];
			result = i2c_send_receive(&rtc, &register_address, sizeof(register_address), time_registers, sizeof(time_registers));
			if (result == I2C_RESULT_OK) {
				logger_log(&logger, "i2c_example", "Raw BCD time registers received; see I2C RX log");
			}
			if (i2c_remove_device(&rtc) != I2C_RESULT_OK) {
				return;
			}
		}
	}
	i2c_deinit(&bus);
}
