#pragma once

#include "driver/i2c_master.h"
#include "volk_core/communication/i2c.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct i2c_esp_context_t {
	i2c_port_num_t port;
	int sda_pin;
	int scl_pin;
	bool enable_internal_pullup; /* Default false: use external pull-ups. */
	uint8_t glitch_ignore_count; /* Default 7. Configure before i2c_init. */
	i2c_master_bus_handle_t bus_handle;
} i2c_esp_context_t;

/* Create once on a zero-initialized context, before i2c_init. One context
 * belongs to one bus. Owns a dedicated hardware port; no direct driver calls,
 * asynchronous callbacks or legacy I2C driver on the same port. */
i2c_adapter_t i2c_esp_create(i2c_esp_context_t *context, i2c_port_num_t port, int sda_pin, int scl_pin);

#ifdef __cplusplus
}
#endif
