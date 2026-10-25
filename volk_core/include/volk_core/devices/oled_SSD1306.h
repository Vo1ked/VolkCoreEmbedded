#pragma once
#include "volk_core/communication/i2c.h"
#include "volk_core/system/gpio_volk.h"
#ifdef __cplusplus
extern "C" {
#endif

/* 128x32 or 128x64 I2C panel. Zero-initialize; one owner task.
 * Optional reset uses gpio_volk and a blocking delay callback (minimum time).
 * Without reset GPIO the board must provide its own power-on reset. */
typedef struct oled_SSD1306_config_t {
	i2c_t *bus;
	uint8_t address; /* 0x3c or 0x3d */
	uint8_t height; /* 32 or 64 */
	bool external_vcc;
	bool use_reset;
	gpio_adapter_t reset_adapter;
	void (*delay_ms)(void *context, uint32_t milliseconds);
	void *delay_context;
	logger_t *logger;
	bool enable_logs;
} oled_SSD1306_config_t;
typedef struct oled_SSD1306_t {
	oled_SSD1306_config_t configuration;
	i2c_device_t device;
	gpio_t reset;
	uint8_t buffer[1024]; /* page-major, bit 0 is top pixel */
	bool initialized;
} oled_SSD1306_t;
i2c_result_t oled_SSD1306_init(oled_SSD1306_t *oled, const oled_SSD1306_config_t *config);
i2c_result_t oled_SSD1306_deinit(oled_SSD1306_t *oled);
i2c_result_t oled_SSD1306_set_power(oled_SSD1306_t *oled, bool enabled);
i2c_result_t oled_SSD1306_set_contrast(oled_SSD1306_t *oled, uint8_t contrast);
i2c_result_t oled_SSD1306_set_inverse(oled_SSD1306_t *oled, bool inverse);
void oled_SSD1306_clear(oled_SSD1306_t *oled, bool filled);
bool oled_SSD1306_set_pixel(oled_SSD1306_t *oled, uint8_t x, uint8_t y, bool enabled);
i2c_result_t oled_SSD1306_update(oled_SSD1306_t *oled);

#ifdef __cplusplus
}
#endif
