#pragma once
#include "volk_core/communication/i2c.h"
#include "volk_core/system/gpio_volk.h"
#ifdef __cplusplus
extern "C" {
#endif

#define MEMORY_AT24C32E_CAPACITY 4096U
#define MEMORY_AT24C32E_PAGE_SIZE 32U
/* Blocking callback must wait AT LEAST the requested milliseconds.
 * Zero-initialize device. Borrowed bus/logger/context must outlive it. */
typedef struct memory_at24c32e_config_t {
	i2c_t *bus;
	uint8_t address; /* 0x50..0x57, matching A2..A0. */
	void (*delay_ms)(void *context, uint32_t milliseconds);
	void *delay_context;
	bool use_write_protect;
	gpio_adapter_t write_protect_adapter;
	logger_t *logger;
	bool enable_logs;
} memory_at24c32e_config_t;
typedef struct memory_at24c32e_t {
	memory_at24c32e_config_t configuration;
	i2c_device_t device;
	gpio_t write_protect;
	bool initialized;
} memory_at24c32e_t;
i2c_result_t
memory_at24c32e_init(memory_at24c32e_t *memory, const memory_at24c32e_config_t *config);
i2c_result_t memory_at24c32e_deinit(memory_at24c32e_t *memory);
i2c_result_t memory_at24c32e_read(memory_at24c32e_t *memory, uint16_t address, uint8_t *data, size_t size);
/* Splits at page boundaries; waits 5 ms and checks ACK after every page.
 * On failure earlier pages may already be written. WP is restored high. */
i2c_result_t memory_at24c32e_write(memory_at24c32e_t *memory, uint16_t address, const uint8_t *data, size_t size);

#ifdef __cplusplus
}
#endif
