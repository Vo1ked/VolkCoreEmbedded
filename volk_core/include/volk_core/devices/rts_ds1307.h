#pragma once
#include "volk_core/communication/i2c.h"
#include "volk_core/system/gpio_volk.h"
#ifdef __cplusplus
extern "C" {
#endif

/* Zero-initialize objects; one owner task. Bus/logger must outlive the device.
 * Weekday is caller-defined 1..7. No automatic time reset. */
typedef struct rts_ds1307_config_t {
	i2c_t *bus;
	logger_t *logger;
	bool enable_logs;
	/* Inclusive 100-year window: base_year..base_year+99.
	 * 0 selects 2000 for compatibility; otherwise valid range is 1..65436.
	 * Register YY remains the last two decimal digits of the full year.
	 * Example: base_year=1970 maps 70..99 to 1970..1999 and 00..69 to
	 * 2000..2069. The window is fixed; no automatic century rollover is
	 * tracked. DS1307 cannot handle Gregorian non-leap century years
	 * automatically. */
	uint16_t base_year;
} rts_ds1307_config_t;
typedef struct rts_ds1307_t {
	rts_ds1307_config_t configuration;
	i2c_device_t device;
	bool initialized;
} rts_ds1307_t;
typedef struct rts_ds1307_time_t {
	uint16_t year;
	uint8_t month, day, weekday, hour, minute, second;
	bool running;
} rts_ds1307_time_t;
i2c_result_t rts_ds1307_init(rts_ds1307_t *rtc, const rts_ds1307_config_t *config);
i2c_result_t rts_ds1307_deinit(rts_ds1307_t *rtc);
i2c_result_t rts_ds1307_get_time(rts_ds1307_t *rtc, rts_ds1307_time_t *time);
/* Writes 24-hour format. running controls CH (oscillator halt). */
i2c_result_t rts_ds1307_set_time(rts_ds1307_t *rtc, const rts_ds1307_time_t *time);
/* rate: 0=1 Hz, 1=4096 Hz, 2=8192 Hz, 3=32768 Hz. */
i2c_result_t rts_ds1307_set_output(rts_ds1307_t *rtc, bool square_wave, uint8_t rate, bool level);
i2c_result_t rts_ds1307_read_ram(rts_ds1307_t *rtc, uint8_t offset, uint8_t *data, size_t size);
i2c_result_t rts_ds1307_write_ram(rts_ds1307_t *rtc, uint8_t offset, const uint8_t *data, size_t size);

#ifdef __cplusplus
}
#endif
