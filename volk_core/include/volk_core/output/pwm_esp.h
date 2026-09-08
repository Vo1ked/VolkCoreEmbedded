#pragma once

#include <driver/gpio.h>
#include <driver/ledc.h>

#include "volk_core/output/pwm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct pwm_esp_context_t {
	gpio_num_t gpio_number;
	ledc_mode_t speed_mode;
	ledc_timer_t timer;
	ledc_channel_t channel;
	ledc_clk_cfg_t clock_source;
} pwm_esp_context_t;

pwm_adapter_t pwm_esp_create(pwm_esp_context_t *context, gpio_num_t gpio_number);

#ifdef __cplusplus
}
#endif
