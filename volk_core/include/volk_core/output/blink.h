#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/system/gpio_volk.h"
#include "volk_core/system/logger.h"
#include "volk_core/timing/async_delay.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum blink_state_t { DISABLED = 0, ENABLED } blink_state_t;

typedef struct blink_config_t {
	async_delay_t *async_delay;
	gpio_adapter_t gpio_adapter;
	bool active_high;
	logger_t *logger;
	bool enable_logs;
} blink_config_t;

typedef struct blink_t blink_t;

struct blink_t {
	blink_config_t configuration;
	gpio_t gpio;
	blink_state_t current_state;
	uint64_t on_milliseconds;
	uint64_t off_milliseconds;
	subscription_id_t delay_subscription_id;
	uint32_t completed_blink_count;
	uint32_t target_blink_count;
	bool initialized;
};

bool blink_init(blink_t *blink, const blink_config_t *configuration);
bool blink_once(blink_t *blink, uint64_t on_milliseconds);
bool blink_repeat(blink_t *blink, uint32_t repeat_count,
				  uint64_t on_milliseconds, uint64_t off_milliseconds);
bool blink_loop(blink_t *blink, uint64_t on_milliseconds,
				uint64_t off_milliseconds);
bool blink_stop(blink_t *blink);
bool blink_set_state(blink_t *blink, blink_state_t state);
blink_state_t blink_get_state(const blink_t *blink);
bool blink_is_running(const blink_t *blink);

#ifdef __cplusplus
}
#endif
