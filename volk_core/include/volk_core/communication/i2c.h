#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "volk_core/system/logger.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum i2c_platform_t { 
	I2C_PLATFORM_UNSPECIFIED = 0,
	 I2C_PLATFORM_ESP32 
 } i2c_platform_t;
typedef enum i2c_result_t { 
	I2C_RESULT_OK = 0, 
	I2C_RESULT_INVALID_ARGUMENT, 
	I2C_RESULT_NOT_INITIALIZED, 
	I2C_RESULT_BUSY, 
	I2C_RESULT_NO_MEMORY, 
	I2C_RESULT_NOT_FOUND, 
	I2C_RESULT_NACK, 
	I2C_RESULT_TIMEOUT, 
	I2C_RESULT_IO_ERROR 
} i2c_result_t;

/* Adapter operations are synchronous. Each successful add_device returns an
 * opaque handle, owned until remove_device succeeds. A failed operation must
 * leave existing resources usable; initialize cleans up on failure. */
typedef struct i2c_adapter_t {
	void *context;
	i2c_platform_t platform;
	i2c_result_t (*initialize)(void *context);
	i2c_result_t (*shutdown)(void *context);
	i2c_result_t (*add_device)(void *context, uint8_t address, uint32_t clock_speed_hz, void **device_handle);
	i2c_result_t (*remove_device)(void *context, void *device_handle);
	i2c_result_t (*probe)(void *context, uint8_t address, int timeout_ms);
	/* One nonempty buffer: write/read. Both: write + repeated START + read.
	 * On failure, RX may be partially changed; no byte count is guaranteed. */
	i2c_result_t (*transfer)(void *context, void *device_handle, const uint8_t *tx_data, size_t tx_size, uint8_t *rx_data, size_t rx_size, int timeout_ms);
} i2c_adapter_t;

/* Named setup to avoid collisions with ESP-IDF's legacy i2c_config_t. */
typedef struct i2c_setup_t {
	i2c_platform_t platform; /* Must match adapter.platform. */
	i2c_adapter_t adapter;
	int timeout_ms;	  /* Required, > 0; synchronous transfer timeout. */
	logger_t *logger; /* Optional; initialize first and keep alive until deinit. */
	bool enable_logs;
} i2c_setup_t;

typedef struct i2c_device_setup_t {
	uint8_t address;		 /* Unshifted 7-bit address, 0x08..0x77. */
	uint32_t clock_speed_hz; /* Required, 1..400000 Hz; respect device limits. */
} i2c_device_setup_t;

/* Zero-initialize bus and devices. One owner task uses a bus and all its
 * devices; busy only guards reentry, it is not a cross-task lock. Do not copy
 * initialized objects or modify their fields. All storage must outlive use. */
typedef struct i2c_t {
	i2c_setup_t setup;
	size_t device_count;
	bool initialized;
	bool busy;
} i2c_t;

typedef struct i2c_device_t {
	i2c_t *bus;
	void *handle;
	i2c_device_setup_t setup;
} i2c_device_t;

/* Defaults: platform from adapter, timeout 100 ms, logs enabled if logger set. */
i2c_setup_t i2c_default_configuration(i2c_adapter_t adapter);
i2c_result_t i2c_init(i2c_t *bus, const i2c_setup_t *setup);
/* Remove every device before deinit; otherwise returns BUSY. */
i2c_result_t i2c_deinit(i2c_t *bus);
i2c_result_t i2c_add_device(i2c_t *bus, i2c_device_t *device, const i2c_device_setup_t *setup);
i2c_result_t i2c_remove_device(i2c_device_t *device);
/* NOT_FOUND is an expected probe result and does not produce an error log. */
i2c_result_t i2c_probe(i2c_t *bus, uint8_t address);
i2c_result_t i2c_send(i2c_device_t *device, const uint8_t *data, size_t size);
i2c_result_t i2c_receive(i2c_device_t *device, uint8_t *data, size_t size);
/* TX and RX must not overlap. Buffers are borrowed only during the call. */
i2c_result_t i2c_send_receive(i2c_device_t *device, const uint8_t *tx_data, size_t tx_size, uint8_t *rx_data, size_t rx_size);
const char *i2c_result_text(i2c_result_t result);

#ifdef __cplusplus
}
#endif
