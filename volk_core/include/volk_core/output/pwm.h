#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*pwm_initialize_callback_t)(void *context, uint32_t frequency_hertz, uint8_t duty_resolution_bits, bool output_invert);
typedef bool (*pwm_set_level_callback_t)(void *context, uint32_t level);
typedef bool (*pwm_set_frequency_callback_t)(void *context, uint32_t frequency_hertz);
typedef bool (*pwm_stop_callback_t)(void *context, bool idle_level);

typedef struct pwm_adapter_t {
	void *context;
	pwm_initialize_callback_t initialize;
	pwm_set_frequency_callback_t set_frequency;
	pwm_set_level_callback_t set_level;
	pwm_stop_callback_t stop;
} pwm_adapter_t;

typedef struct pwm_config_t {
	pwm_adapter_t adapter;
	uint32_t frequency_hertz;
	uint8_t duty_resolution_bits;
	bool output_invert;
} pwm_config_t;

typedef struct pwm_t {
	pwm_config_t configuration;
	uint32_t current_level;
	uint32_t maximum_level;
	bool initialized;
} pwm_t;

pwm_config_t pwm_default_configuration(pwm_adapter_t adapter);
bool pwm_init(pwm_t *pwm, const pwm_config_t *configuration);
bool pwm_set_frequency(pwm_t *pwm, uint32_t frequency_hertz);
bool pwm_set_level(pwm_t *pwm, uint32_t level);
bool pwm_stop(pwm_t *pwm, bool idle_level);
uint32_t pwm_get_level(const pwm_t *pwm);
uint32_t pwm_get_maximum_level(const pwm_t *pwm);

#ifdef __cplusplus
}
#endif
