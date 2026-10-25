#include "volk_core/devices/rts_ds1307.h"
#include <string.h>
static i2c_result_t report(rts_ds1307_t *rtc, i2c_result_t result) {
	if (rtc && rtc->configuration.enable_logs && rtc->configuration.logger && result != I2C_RESULT_OK)
		logger_error(rtc->configuration.logger, "rts_ds1307", i2c_result_text(result));
	return result;
}
static uint8_t bcd(uint8_t value) {
	return (uint8_t)((value / 10U) * 16U + value % 10U);
}
static uint8_t decimal(uint8_t value) {
	return (uint8_t)((value >> 4) * 10U + (value & 15U));
}
static bool valid_bcd(uint8_t value) {
	return (value & 15U) <= 9U && (value >> 4) <= 9U;
}
static bool valid_time(const rts_ds1307_t *rtc, const rts_ds1307_time_t *timestamp) {
	static const uint8_t days[] = {31, 28, 31, 30, 31, 30,
								   31, 31, 30, 31, 30, 31};
	const uint32_t base_year = rtc->configuration.base_year;
	if (!timestamp || timestamp->year < base_year || timestamp->year > base_year + 99U || timestamp->month < 1 || timestamp->month > 12 || timestamp->weekday < 1 || timestamp->weekday > 7 || timestamp->hour > 23 || timestamp->minute > 59 || timestamp->second > 59)
		return false;
	const bool leap_year = timestamp->year % 4U == 0U && (timestamp->year % 100U != 0U || timestamp->year % 400U == 0U);
	return timestamp->day >= 1 && timestamp->day <= days[timestamp->month - 1] + (timestamp->month == 2 && leap_year);
}
i2c_result_t rts_ds1307_init(rts_ds1307_t *rtc, const rts_ds1307_config_t *config) {
	if (!rtc || !config || !config->bus || config->base_year > UINT16_MAX - 99U)
		return I2C_RESULT_INVALID_ARGUMENT;
	if (rtc->initialized)
		return I2C_RESULT_BUSY;
	rtc->configuration = *config;
	if (rtc->configuration.base_year == 0U)
		rtc->configuration.base_year = 2000U;
	const i2c_device_setup_t device_setup = {.address = 0x68,
											 .clock_speed_hz = 100000};
	i2c_result_t result = i2c_add_device(config->bus, &rtc->device, &device_setup);
	rtc->initialized = result == I2C_RESULT_OK;
	return report(rtc, result);
}
i2c_result_t rts_ds1307_deinit(rts_ds1307_t *rtc) {
	if (!rtc || !rtc->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	i2c_result_t result = i2c_remove_device(&rtc->device);
	if (result == I2C_RESULT_OK)
		rtc->initialized = false;
	return report(rtc, result);
}
i2c_result_t rts_ds1307_get_time(rts_ds1307_t *rtc, rts_ds1307_time_t *time) {
	if (!rtc || !rtc->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	if (!time)
		return I2C_RESULT_INVALID_ARGUMENT;
	uint8_t address = 0, data[7];
	i2c_result_t result = i2c_send_receive(&rtc->device, &address, 1, data, 7);
	if (result != I2C_RESULT_OK)
		return report(rtc, result);
	uint8_t hour = data[2] & ((data[2] & 0x40) ? 0x1f : 0x3f);
	if (!valid_bcd(data[0] & 0x7f) || !valid_bcd(data[1]) || !valid_bcd(hour) ||
		!valid_bcd(data[4]) || !valid_bcd(data[5]) || !valid_bcd(data[6]) ||
		(data[2] & 0x80))
		return report(rtc, I2C_RESULT_IO_ERROR);
	/* Pick the unique year in the configured window with these last digits. */
	const uint32_t base_year = rtc->configuration.base_year;
	const uint16_t year =
		(uint16_t)(base_year + (decimal(data[6]) + 100U - base_year % 100U) % 100U);
	rts_ds1307_time_t timestamp = {.year = year,
								   .month = decimal(data[5]),
								   .day = decimal(data[4]),
								   .weekday = data[3],
								   .hour = decimal(hour),
								   .minute = decimal(data[1]),
								   .second = decimal(data[0] & 0x7f),
								   .running = !(data[0] & 0x80)};
	if (data[2] & 0x40) {
		if (timestamp.hour < 1 || timestamp.hour > 12)
			return report(rtc, I2C_RESULT_IO_ERROR);
		timestamp.hour = (uint8_t)(timestamp.hour % 12 + ((data[2] & 0x20) ? 12 : 0));
	}
	if (!valid_time(rtc, &timestamp))
		return report(rtc, I2C_RESULT_IO_ERROR);
	*time = timestamp;
	return I2C_RESULT_OK;
}
i2c_result_t rts_ds1307_set_time(rts_ds1307_t *rtc, const rts_ds1307_time_t *timestamp) {
	if (!rtc || !rtc->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	if (!valid_time(rtc, timestamp))
		return I2C_RESULT_INVALID_ARGUMENT;
	const uint8_t data[] = {0,
							(uint8_t)(bcd(timestamp->second) | (timestamp->running ? 0 : 0x80)),
							bcd(timestamp->minute),
							bcd(timestamp->hour),
							timestamp->weekday,
							bcd(timestamp->day),
							bcd(timestamp->month),
							bcd((uint8_t)(timestamp->year % 100U))};
	return report(rtc, i2c_send(&rtc->device, data, sizeof(data)));
}
i2c_result_t rts_ds1307_set_output(rts_ds1307_t *rtc, bool square_wave, uint8_t rate, bool level) {
	if (!rtc || !rtc->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	if (rate > 3)
		return I2C_RESULT_INVALID_ARGUMENT;
	const uint8_t data[] = {
		7, (uint8_t)((square_wave ? 0x10 : 0) | (level ? 0x80 : 0) | rate)};
	return report(rtc, i2c_send(&rtc->device, data, 2));
}
i2c_result_t rts_ds1307_read_ram(rts_ds1307_t *rtc, uint8_t offset, uint8_t *data, size_t size) {
	if (!rtc || !rtc->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	if (!data || !size || offset >= 56 || size > 56U - offset)
		return I2C_RESULT_INVALID_ARGUMENT;
	uint8_t address = 8 + offset;
	return report(rtc, i2c_send_receive(&rtc->device, &address, 1, data, size));
}
i2c_result_t rts_ds1307_write_ram(rts_ds1307_t *rtc, uint8_t offset, const uint8_t *data, size_t size) {
	if (!rtc || !rtc->initialized)
		return I2C_RESULT_NOT_INITIALIZED;
	if (!data || !size || offset >= 56 || size > 56U - offset)
		return I2C_RESULT_INVALID_ARGUMENT;
	uint8_t packet[57];
	packet[0] = 8 + offset;
	memcpy(packet + 1, data, size);
	return report(rtc, i2c_send(&rtc->device, packet, size + 1));
}
