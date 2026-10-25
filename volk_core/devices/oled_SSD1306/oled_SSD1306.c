#include "volk_core/devices/oled_SSD1306.h"
#include <string.h>

/* SSD1306 command opcodes (datasheet, command table). */
typedef enum oled_SSD1306_command_t {
	SSD1306_CMD_SET_ADDRESSING_MODE = 0x20, /* Next byte selects RAM addressing mode. */
	SSD1306_CMD_SET_COLUMN_RANGE = 0x21, /* Next two bytes: first/last column. */
	SSD1306_CMD_SET_PAGE_RANGE = 0x22, /* Next two bytes: first/last RAM page. */
	SSD1306_CMD_DISABLE_SCROLL = 0x2e, /* Stop hardware scrolling. */
	SSD1306_CMD_SET_START_LINE_0 = 0x40, /* Display starts at RAM row 0. */
	SSD1306_CMD_SET_CONTRAST = 0x81, /* Next byte: segment current / contrast. */
	SSD1306_CMD_SET_CHARGE_PUMP = 0x8d, /* Next byte enables/disables internal pump. */
	SSD1306_CMD_SEGMENT_REMAP = 0xa1, /* RAM column 127 maps to SEG0. */
	SSD1306_CMD_DISPLAY_FROM_RAM = 0xa4, /* Display pixels stored in GDDRAM. */
	SSD1306_CMD_NORMAL_DISPLAY = 0xa6, /* RAM bit 1 lights a pixel. */
	SSD1306_CMD_INVERSE_DISPLAY = 0xa7, /* RAM bit 0 lights a pixel. */
	SSD1306_CMD_SET_MULTIPLEX = 0xa8, /* Next byte: active COM count minus 1. */
	SSD1306_CMD_DISPLAY_OFF = 0xae, /* Disable panel output. */
	SSD1306_CMD_DISPLAY_ON = 0xaf, /* Enable panel output. */
	SSD1306_CMD_COM_SCAN_REVERSE = 0xc8, /* Scan from COM[N-1] to COM0. */
	SSD1306_CMD_SET_DISPLAY_OFFSET = 0xd3, /* Next byte: vertical shift. */
	SSD1306_CMD_SET_CLOCK = 0xd5, /* Next byte: oscillator and clock divider. */
	SSD1306_CMD_SET_PRECHARGE = 0xd9, /* Next byte: phase 2 / phase 1 durations. */
	SSD1306_CMD_SET_COM_PINS = 0xda, /* Next byte: COM pin wiring configuration. */
	SSD1306_CMD_SET_VCOMH = 0xdb /* Next byte: COM deselect voltage level. */
} oled_SSD1306_command_t;

/* I2C control bytes are not display commands, even when values coincide. */
typedef enum oled_SSD1306_control_t {
	SSD1306_CONTROL_COMMANDS = 0x00, /* Co=0, D/C#=0: remaining bytes are commands/arguments. */
	SSD1306_CONTROL_DATA = 0x40 /* Co=0, D/C#=1: remaining bytes are GDDRAM data. */
} oled_SSD1306_control_t;

/* Arguments used by this module's initialization profile. */
typedef enum oled_SSD1306_setting_t {
	SSD1306_ADDRESSING_HORIZONTAL = 0x00, /* Advance column first, then page. */
	SSD1306_DISPLAY_OFFSET_0 = 0x00, /* No vertical shift. */
	SSD1306_COM_PINS_128X32 = 0x02, /* Sequential COM pins, no left/right remap. */
	SSD1306_COM_PINS_128X64 = 0x12, /* Alternative COM pins, no left/right remap. */
	SSD1306_CLOCK_DEFAULT = 0x80, /* Oscillator code 8, divide ratio 1. */
	SSD1306_CONTRAST_INITIAL = 0x7f, /* Initial contrast code 127 of 255. */
	SSD1306_PRECHARGE_EXTERNAL_VCC = 0x22, /* Phase 1: 2 DCLK; phase 2: 2 DCLK. */
	SSD1306_PRECHARGE_CHARGE_PUMP = 0xf1, /* Phase 1: 1 DCLK; phase 2: 15 DCLK. */
	SSD1306_VCOMH_077_VCC = 0x20, /* COM deselect level approximately 0.77 * VCC. */
	SSD1306_CHARGE_PUMP_DISABLED = 0x10, /* External panel VCC supply. */
	SSD1306_CHARGE_PUMP_ENABLED = 0x14 /* Generate panel VCC with internal pump. */
} oled_SSD1306_setting_t;

static i2c_result_t report(oled_SSD1306_t *oled, i2c_result_t result) {
	if (oled && oled->configuration.enable_logs && oled->configuration.logger && result != I2C_RESULT_OK)
		logger_error(oled->configuration.logger, "oled_SSD1306", i2c_result_text(result));
	return result;
}
static i2c_result_t command(oled_SSD1306_t *oled, uint8_t opcode, uint8_t value, bool has_argument) {
	if (!oled || !oled->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	const uint8_t packet[] = {SSD1306_CONTROL_COMMANDS, opcode, value};
	return report(oled, i2c_send(&oled->device, packet, has_argument ? 3 : 2));
}
i2c_result_t oled_SSD1306_init(oled_SSD1306_t *oled, const oled_SSD1306_config_t *config) {
	if (!oled || !config || !config->bus || (config->height != 32 && config->height != 64) ||
		(config->address != 0x3c && config->address != 0x3d) ||
		(config->use_reset && !config->delay_ms))
		return I2C_RESULT_INVALID_ARGUMENT;
	if (oled->initialized)
		return I2C_RESULT_BUSY;
	oled->configuration = *config;
	if (config->use_reset) {
		const gpio_settings_t gpio_settings = {.adapter = config->reset_adapter,
											   .direction = GPIO_DIRECTION_OUTPUT,
											   .pull = GPIO_PULL_NONE};
		if (!gpio_init(&oled->reset, &gpio_settings) || !gpio_write(&oled->reset, true))
			return report(oled, I2C_RESULT_IO_ERROR);
		config->delay_ms(config->delay_context, 1);
		if (!gpio_write(&oled->reset, false))
			return report(oled, I2C_RESULT_IO_ERROR);
		config->delay_ms(config->delay_context, 1);
		if (!gpio_write(&oled->reset, true))
			return report(oled, I2C_RESULT_IO_ERROR);
		config->delay_ms(config->delay_context, 1);
	}
	const i2c_device_setup_t device_setup = {.address = config->address,
											 .clock_speed_hz = 100000};
	i2c_result_t result = i2c_add_device(config->bus, &oled->device, &device_setup);
	if (result != I2C_RESULT_OK)
		return report(oled, result);
	const uint8_t sequence[] = {
		SSD1306_CONTROL_COMMANDS, // I2C prefix: commands and their arguments follow.
		SSD1306_CMD_DISPLAY_OFF, // Keep panel off while configuring and clearing RAM.
		SSD1306_CMD_SET_MULTIPLEX, // Set the number of active display rows.
		(uint8_t)(config->height - 1), // 0x1f for 32 rows; 0x3f for 64 rows.
		SSD1306_CMD_SET_DISPLAY_OFFSET, // Set vertical display shift.
		SSD1306_DISPLAY_OFFSET_0, // Start without a vertical shift.
		SSD1306_CMD_SET_START_LINE_0, // First displayed RAM row is row 0; no argument.
		SSD1306_CMD_SET_ADDRESSING_MODE, // Select how RAM write addresses advance.
		SSD1306_ADDRESSING_HORIZONTAL, // Write columns left to right, then next page.
		SSD1306_CMD_SEGMENT_REMAP, // Map column 127 to SEG0 for panel orientation.
		SSD1306_CMD_COM_SCAN_REVERSE, // Reverse COM scan for panel orientation.
		SSD1306_CMD_SET_COM_PINS, // Match COM output wiring to the panel.
		(uint8_t)(config->height == 64 ? SSD1306_COM_PINS_128X64 : SSD1306_COM_PINS_128X32), // Alternative / sequential wiring.
		SSD1306_CMD_SET_CLOCK, // Configure oscillator frequency and clock divider.
		SSD1306_CLOCK_DEFAULT, // Oscillator code 8; divide ratio 1.
		SSD1306_CMD_SET_CONTRAST, // Set initial pixel current / contrast.
		SSD1306_CONTRAST_INITIAL, // Contrast code 0x7f.
		SSD1306_CMD_SET_PRECHARGE, // Set pixel precharge phase durations.
		(uint8_t)(config->external_vcc ? SSD1306_PRECHARGE_EXTERNAL_VCC : SSD1306_PRECHARGE_CHARGE_PUMP), // External supply / pump timing.
		SSD1306_CMD_SET_VCOMH, // Configure COM deselect voltage.
		SSD1306_VCOMH_077_VCC, // Approximately 0.77 * VCC.
		SSD1306_CMD_SET_CHARGE_PUMP, // Configure the internal panel voltage generator.
		(uint8_t)(config->external_vcc ? SSD1306_CHARGE_PUMP_DISABLED : SSD1306_CHARGE_PUMP_ENABLED), // Disable for external VCC; otherwise enable.
		SSD1306_CMD_DISPLAY_FROM_RAM, // Use GDDRAM pixels instead of forcing all pixels on.
		SSD1306_CMD_NORMAL_DISPLAY, // Bit 1 means lit pixel, without inversion.
		SSD1306_CMD_DISABLE_SCROLL, // Stop scrolling before updating GDDRAM.
	};
	result = i2c_send(&oled->device, sequence, sizeof(sequence));
	/* Keep ownership on init failure so caller can retry deinit if removal fails. */
	oled->initialized = true;
	if (result == I2C_RESULT_OK) {
		oled_SSD1306_clear(oled, false);
		result = oled_SSD1306_update(oled);
	}
	if (result == I2C_RESULT_OK)
		result = oled_SSD1306_set_power(oled, true);
	if (result != I2C_RESULT_OK) {
		i2c_result_t cleanup_result = oled_SSD1306_deinit(oled);
		if (cleanup_result != I2C_RESULT_OK)
			return report(oled, cleanup_result);
	}
	return report(oled, result);
}
i2c_result_t oled_SSD1306_deinit(oled_SSD1306_t *oled) {
	if (!oled || !oled->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	i2c_result_t result = i2c_remove_device(&oled->device);
	if (result == I2C_RESULT_OK)
		oled->initialized = false;
	return report(oled, result);
}
i2c_result_t oled_SSD1306_set_power(oled_SSD1306_t *oled, bool enabled) {
	return command(oled, enabled ? SSD1306_CMD_DISPLAY_ON : SSD1306_CMD_DISPLAY_OFF, 0, false);
}
i2c_result_t oled_SSD1306_set_contrast(oled_SSD1306_t *oled, uint8_t contrast) {
	return command(oled, SSD1306_CMD_SET_CONTRAST, contrast, true);
}
i2c_result_t oled_SSD1306_set_inverse(oled_SSD1306_t *oled, bool inverse) {
	return command(oled, inverse ? SSD1306_CMD_INVERSE_DISPLAY : SSD1306_CMD_NORMAL_DISPLAY, 0, false);
}
void oled_SSD1306_clear(oled_SSD1306_t *oled, bool filled) {
	if (oled && oled->initialized)
		memset(oled->buffer, filled ? 0xff : 0, sizeof(oled->buffer));
}
bool oled_SSD1306_set_pixel(oled_SSD1306_t *oled, uint8_t x, uint8_t y, bool enabled) {
	if (!oled || !oled->initialized || x >= 128 || y >= oled->configuration.height)
		return false;
	uint8_t *pixel = &oled->buffer[(y / 8U) * 128U + x];
	uint8_t mask = (uint8_t)(1U << (y % 8U));
	if (enabled)
		*pixel |= mask;
	else
		*pixel &= (uint8_t)~mask;
	return true;
}
i2c_result_t oled_SSD1306_update(oled_SSD1306_t *oled) {
	if (!oled || !oled->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	const uint8_t window[] = {
		SSD1306_CONTROL_COMMANDS, // I2C command stream.
		SSD1306_CMD_SET_COLUMN_RANGE, // Set horizontal RAM write limits.
		0, // First column.
		127, // Last column, inclusive.
		SSD1306_CMD_SET_PAGE_RANGE, // Set vertical RAM write limits.
		0, // First page (8 pixel rows per page).
		(uint8_t)(oled->configuration.height / 8 - 1), // Last page: 3 or 7.
	};
	i2c_result_t result = i2c_send(&oled->device, window, sizeof(window));
	for (size_t offset = 0; result == I2C_RESULT_OK && offset < (size_t)oled->configuration.height * 16U; offset += 16) {
		uint8_t packet[17] = {SSD1306_CONTROL_DATA};
		memcpy(packet + 1, oled->buffer + offset, 16);
		result = i2c_send(&oled->device, packet, sizeof(packet));
	}
	return report(oled, result);
}
