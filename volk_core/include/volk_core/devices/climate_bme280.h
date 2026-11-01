#pragma once

#include "volk_core/communication/spi.h"
#include "volk_core/timing/time_counter.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct climate_bme280_config_t {
	spi_t *bus;
	int cs_pin;
	uint32_t clock_speed_hz;	 /* Zero selects 1 MHz; maximum 10 MHz. Mode 0, MSB first, 4-wire. */
	time_counter_t time_counter; /* Required monotonic milliseconds; context is borrowed. */
	logger_t *logger;
	bool enable_logs;
} climate_bme280_config_t;

typedef struct climate_bme280_reading_t {
	float temperature_celsius;
	float humidity_percent;
	float pressure_hpa;
} climate_bme280_reading_t;

typedef struct climate_bme280_calibration_t {
	uint16_t t1, p1;
	int16_t t2, t3, p2, p3, p4, p5, p6, p7, p8, p9;
	uint8_t h1, h3;
	int16_t h2, h4, h5;
	int8_t h6;
} climate_bme280_calibration_t;

/* Zero-initialize. One owner task; do not copy a live object. The bus, clock
 * context and optional logger must outlive the sensor. No dynamic allocation
 * or conversion-wait loops. SPI transactions themselves are synchronous. */
typedef struct climate_bme280_t {
	climate_bme280_config_t configuration;
	spi_bus_device_t device;
	climate_bme280_calibration_t calibration;
	uint64_t operation_started_milliseconds;
	bool initialized; /* Owns a bus handle, including when cleanup failed. */
	bool resetting;
	bool measuring;
} climate_bme280_t;

/* Checks chip ID and issues reset. Reset completion/calibration are deferred
 * to start_measurement(). On failure with initialized=true, retry deinit(). */
spi_result_t climate_bme280_init(climate_bme280_t *sensor, const climate_bme280_config_t *configuration);
spi_result_t climate_bme280_deinit(climate_bme280_t *sensor);
/* Forced measurement, oversampling x1 for T/P/H, filter off. BUSY means reset
 * or a previous measurement is pending; call again on a later scheduler tick.
 * Reset and conversion timeouts are 100 ms. Reinitialize after other errors. */
spi_result_t climate_bme280_start_measurement(climate_bme280_t *sensor);
/* BUSY until at least 10 ms have passed and conversion has finished.
 * Call after start_measurement succeeds. Output changes only on success.
 * Rejects invalid/sentinel data and T/P outside -40..85 C / 300..1100 hPa;
 * compensated humidity is clamped to 0..100%, as specified by Bosch. */
spi_result_t climate_bme280_read(climate_bme280_t *sensor, climate_bme280_reading_t *reading);

#ifdef __cplusplus
}
#endif
