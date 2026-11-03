#include "volk_core/devices/climate_bme280.h"

#include <math.h>
#include <string.h>

enum {
	register_calibration_tp = 0x88,
	register_id = 0xd0,
	register_reset = 0xe0,
	register_calibration_h = 0xe1,
	register_ctrl_hum = 0xf2,
	register_ctrl_meas = 0xf4,
	register_config = 0xf5,
	register_data = 0xf7,
	chip_id = 0x60,
	ctrl_sleep = 0x24,
	ctrl_forced = 0x25,
	operation_timeout_milliseconds = 100,
};

static spi_result_t report(climate_bme280_t *sensor, spi_result_t result) {
	if (sensor && sensor->configuration.enable_logs && sensor->configuration.logger && result != SPI_RESULT_OK && result != SPI_RESULT_BUSY) {
		logger_error(sensor->configuration.logger, "climate_bme280", spi_result_text(result));
	}
	return result;
}

static uint64_t now_milliseconds(const climate_bme280_t *sensor) { return sensor->configuration.time_counter.get_milliseconds(sensor->configuration.time_counter.context); }

static spi_result_t read_registers(climate_bme280_t *sensor, uint8_t address, uint8_t *data, size_t size) {
	uint8_t tx[27] = {0}, rx[27];
	if (!data || size == 0 || size > sizeof(tx) - 1) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	tx[0] = address | 0x80U;
	const spi_result_t result = spi_send_receive(&sensor->device, tx, rx, size + 1);
	if (result == SPI_RESULT_OK) {
		memcpy(data, rx + 1, size);
	}
	return result;
}

static spi_result_t write_register(climate_bme280_t *sensor, uint8_t address, uint8_t value) {
	const uint8_t packet[] = {address & 0x7fU, value};
	return spi_send(&sensor->device, packet, sizeof(packet));
}

static spi_result_t check_identity(climate_bme280_t *sensor) {
	uint8_t identity = 0;
	const spi_result_t result = read_registers(sensor, register_id, &identity, 1);
	return result == SPI_RESULT_OK && identity != chip_id ? SPI_RESULT_IO_ERROR : result;
}

static uint16_t unsigned_word(const uint8_t *bytes) { return (uint16_t)((uint16_t)bytes[1] << 8 | bytes[0]); }

static int16_t signed_word(const uint8_t *bytes) {
	const uint16_t value = unsigned_word(bytes);
	return (int16_t)(value & 0x8000U ? (int32_t)value - 65536 : value);
}

static int16_t signed_12_bits(uint16_t value) { return (int16_t)(value & 0x800U ? (int32_t)value - 4096 : value); }

static spi_result_t load_calibration(climate_bme280_t *sensor) {
	uint8_t tp[26], h[7];
	spi_result_t result = read_registers(sensor, register_calibration_tp, tp, sizeof(tp));
	if (result == SPI_RESULT_OK) {
		result = read_registers(sensor, register_calibration_h, h, sizeof(h));
	}
	if (result != SPI_RESULT_OK) {
		return result;
	}
	const climate_bme280_calibration_t calibration = {
		.t1 = unsigned_word(tp),
		.t2 = signed_word(tp + 2),
		.t3 = signed_word(tp + 4),
		.p1 = unsigned_word(tp + 6),
		.p2 = signed_word(tp + 8),
		.p3 = signed_word(tp + 10),
		.p4 = signed_word(tp + 12),
		.p5 = signed_word(tp + 14),
		.p6 = signed_word(tp + 16),
		.p7 = signed_word(tp + 18),
		.p8 = signed_word(tp + 20),
		.p9 = signed_word(tp + 22),
		.h1 = tp[25],
		.h2 = signed_word(h),
		.h3 = h[2],
		.h4 = signed_12_bits((uint16_t)h[3] * 16U + (h[4] & 0x0fU)),
		.h5 = signed_12_bits((uint16_t)h[5] * 16U + (h[4] >> 4)),
		.h6 = (int8_t)(h[6] & 0x80U ? (int)h[6] - 256 : h[6]),
	};
	if (calibration.t1 == 0 || calibration.t1 == UINT16_MAX || calibration.p1 == 0 || calibration.p1 == UINT16_MAX || calibration.h2 == 0) {
		return SPI_RESULT_IO_ERROR;
	}
	sensor->calibration = calibration;
	return SPI_RESULT_OK;
}

static spi_result_t finish_reset(climate_bme280_t *sensor) {
	const uint64_t elapsed = now_milliseconds(sensor) - sensor->operation_started_milliseconds;
	if (elapsed < 3) {
		return SPI_RESULT_BUSY;
	}
	uint8_t status = 0;
	spi_result_t result = read_registers(sensor, 0xf3, &status, 1);
	if (result != SPI_RESULT_OK) {
		return result;
	}
	if (status & 0x09U) {
		return elapsed >= operation_timeout_milliseconds ? SPI_RESULT_IO_ERROR : SPI_RESULT_BUSY;
	}
	result = load_calibration(sensor);
	if (result == SPI_RESULT_OK) {
		result = write_register(sensor, register_config, 0); /* Filter off, 4-wire SPI. */
	}
	if (result == SPI_RESULT_OK) {
		result = write_register(sensor, register_ctrl_hum, 1);
	}
	if (result == SPI_RESULT_OK) {
		result = write_register(sensor, register_ctrl_meas, ctrl_sleep); /* Latch humidity oversampling. */
	}
	if (result == SPI_RESULT_OK) {
		sensor->resetting = false;
	}
	return result;
}

/* Validate persistent settings too: a power reset or floating MISO must not
 * turn a successful SPI transaction into a plausible stale reading. */
static spi_result_t check_configuration(climate_bme280_t *sensor, uint8_t *status, uint8_t *mode) {
	uint8_t registers[4];
	const spi_result_t result = read_registers(sensor, register_ctrl_hum, registers, sizeof(registers));
	if (result != SPI_RESULT_OK) {
		return result;
	}
	if ((registers[0] & 0x07U) != 1 || (registers[2] & 0xfcU) != ctrl_sleep || (registers[3] & 0xfdU) != 0) {
		return SPI_RESULT_IO_ERROR;
	}
	*status = registers[1];
	*mode = registers[2] & 0x03U;
	return SPI_RESULT_OK;
}

spi_result_t climate_bme280_init(climate_bme280_t *sensor, const climate_bme280_config_t *configuration) {
	if (!sensor || !configuration || !configuration->bus || configuration->cs_pin < 0 || configuration->clock_speed_hz > 10000000U || !configuration->time_counter.get_milliseconds) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	if (sensor->initialized || sensor->device.handle) {
		return SPI_RESULT_BUSY;
	}
	sensor->configuration = *configuration;
	const uint32_t frequency = configuration->clock_speed_hz ? configuration->clock_speed_hz : 1000000U;
	const spi_device_setup_t device_configuration = spi_default_device_configuration(configuration->cs_pin, frequency);
	spi_result_t result = spi_add_device(configuration->bus, &sensor->device, &device_configuration);
	if (result != SPI_RESULT_OK) {
		return report(sensor, result);
	}
	sensor->initialized = true;
	result = check_identity(sensor);
	if (result == SPI_RESULT_OK) {
		result = write_register(sensor, register_reset, 0xb6);
	}
	if (result != SPI_RESULT_OK) {
		/* A failed remove retains the handle and initialized flag for retry. */
		climate_bme280_deinit(sensor);
		return report(sensor, result);
	}
	sensor->resetting = true;
	sensor->measuring = false;
	sensor->operation_started_milliseconds = now_milliseconds(sensor);
	return SPI_RESULT_OK;
}

spi_result_t climate_bme280_deinit(climate_bme280_t *sensor) {
	if (!sensor || !sensor->initialized) {
		return SPI_RESULT_NOT_INITIALIZED;
	}
	const spi_result_t result = spi_remove_device(&sensor->device);
	if (result == SPI_RESULT_OK) {
		sensor->initialized = false;
		sensor->resetting = false;
		sensor->measuring = false;
	}
	return report(sensor, result);
}

spi_result_t climate_bme280_start_measurement(climate_bme280_t *sensor) {
	if (!sensor || !sensor->initialized) {
		return SPI_RESULT_NOT_INITIALIZED;
	}
	if (sensor->measuring) {
		return SPI_RESULT_BUSY;
	}
	// The ID register may still be unavailable immediately after soft reset.
	if (sensor->resetting && now_milliseconds(sensor) - sensor->operation_started_milliseconds < 3) {
		return SPI_RESULT_BUSY;
	}
	spi_result_t result = check_identity(sensor);
	if (result == SPI_RESULT_OK && sensor->resetting) {
		result = finish_reset(sensor);
	}
	uint8_t status = 0, mode = 0;
	if (result == SPI_RESULT_OK) {
		result = check_configuration(sensor, &status, &mode);
	}
	if (result == SPI_RESULT_OK && ((status & 0x09U) || mode != 0)) {
		result = SPI_RESULT_IO_ERROR;
	}
	if (result == SPI_RESULT_OK) {
		result = write_register(sensor, register_ctrl_meas, ctrl_forced);
	}
	if (result == SPI_RESULT_OK) {
		sensor->measuring = true;
		sensor->operation_started_milliseconds = now_milliseconds(sensor);
	}
	return report(sensor, result);
}

static bool compensate(const climate_bme280_calibration_t *c, const uint8_t *data, climate_bme280_reading_t *reading) {
	const uint32_t raw_p = (uint32_t)data[0] << 12 | (uint32_t)data[1] << 4 | data[2] >> 4;
	const uint32_t raw_t = (uint32_t)data[3] << 12 | (uint32_t)data[4] << 4 | data[5] >> 4;
	const uint32_t raw_h = (uint32_t)data[6] << 8 | data[7];
	if (raw_t == 0x80000U || raw_p == 0x80000U || raw_h == 0x8000U) {
		return false;
	}
	/* Bosch BME280 datasheet, Appendix A: double-precision compensation.
	 * Keep t_fine local so all three values belong to this one burst read. */
	const double delta_t = raw_t / 131072.0 - c->t1 / 8192.0;
	const double fine_t = (raw_t / 16384.0 - c->t1 / 1024.0) * c->t2 + delta_t * delta_t * c->t3;
	const double temperature = fine_t / 5120.0;
	const double delta_p = fine_t / 2.0 - 64000.0;
	const double pressure_offset = delta_p * delta_p * c->p6 / 32768.0 + delta_p * c->p5 * 2.0;
	const double pressure_divisor = (1.0 + (c->p3 * delta_p * delta_p / 524288.0 + c->p2 * delta_p) / 524288.0 / 32768.0) * c->p1;
	if (pressure_divisor <= 0.0) {
		return false;
	}
	double pressure = (1048576.0 - raw_p - (pressure_offset / 4.0 + c->p4 * 65536.0) / 4096.0) * 6250.0 / pressure_divisor;
	pressure += (c->p9 * pressure * pressure / 2147483648.0 + pressure * c->p8 / 32768.0 + c->p7) / 16.0;
	const double delta_h = fine_t - 76800.0;
	double humidity = (raw_h - (c->h4 * 64.0 + c->h5 * delta_h / 16384.0)) * (c->h2 / 65536.0 * (1.0 + c->h6 * delta_h / 67108864.0 * (1.0 + c->h3 * delta_h / 67108864.0)));
	humidity *= 1.0 - c->h1 * humidity / 524288.0;
	if (!isfinite(temperature) || !isfinite(pressure) || !isfinite(humidity) || temperature < -40.0 || temperature > 85.0 || pressure < 30000.0 || pressure > 110000.0) {
		return false;
	}
	*reading = (climate_bme280_reading_t){.temperature_celsius = (float)temperature, .pressure_hpa = (float)(pressure / 100.0), .humidity_percent = (float)(humidity < 0.0 ? 0.0 : humidity > 100.0 ? 100.0 : humidity)};
	return true;
}

spi_result_t climate_bme280_read(climate_bme280_t *sensor, climate_bme280_reading_t *reading) {
	if (!sensor || !sensor->initialized) {
		return SPI_RESULT_NOT_INITIALIZED;
	}
	if (!reading || !sensor->measuring) {
		return SPI_RESULT_INVALID_ARGUMENT;
	}
	const uint64_t elapsed = now_milliseconds(sensor) - sensor->operation_started_milliseconds;
	if (elapsed < 10) {
		return SPI_RESULT_BUSY;
	}
	spi_result_t result = check_identity(sensor);
	uint8_t status = 0, mode = 0;
	if (result == SPI_RESULT_OK) {
		result = check_configuration(sensor, &status, &mode);
	}
	if (result == SPI_RESULT_OK && ((status & 0x09U) || mode != 0)) {
		result = elapsed >= operation_timeout_milliseconds ? SPI_RESULT_IO_ERROR : SPI_RESULT_BUSY;
	}
	if (result == SPI_RESULT_OK) {
		uint8_t data[8];
		result = read_registers(sensor, register_data, data, sizeof(data));
		if (result == SPI_RESULT_OK && !compensate(&sensor->calibration, data, reading)) {
			result = SPI_RESULT_IO_ERROR;
		}
	}
	if (result != SPI_RESULT_BUSY) {
		sensor->measuring = false;
	}
	return report(sensor, result);
}
