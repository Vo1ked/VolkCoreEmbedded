#include "volk_core/output/pwm_esp.h"

#include <stddef.h>
#include <string.h>

static bool initialize(void *context, uint32_t frequency_hertz, uint8_t duty_resolution_bits, bool output_invert) {
	pwm_esp_context_t *esp_context = context;
	if (esp_context == NULL || !GPIO_IS_VALID_OUTPUT_GPIO(esp_context->gpio_number)) {
		return false;
	}

	const ledc_timer_config_t timer_configuration = {
		.speed_mode = esp_context->speed_mode, 
		.duty_resolution = (ledc_timer_bit_t)duty_resolution_bits, 
		.timer_num = esp_context->timer, 
		.freq_hz = frequency_hertz, 
		.clk_cfg = esp_context->clock_source};

	if (ledc_timer_config(&timer_configuration) != ESP_OK) {
		return false;
	}
	if (ledc_fade_func_install(0) != ESP_OK) {
		return false;
	}
	const ledc_channel_config_t channel_configuration = {
		.gpio_num = (int)esp_context->gpio_number,
		.speed_mode = esp_context->speed_mode, 
		.channel = esp_context->channel, 
		.intr_type = LEDC_INTR_DISABLE, 
		.timer_sel = esp_context->timer, 
		.duty = 0U, 
		.hpoint = 0U, 
		.flags.output_invert = output_invert ? 1U : 0U};

	return ledc_channel_config(&channel_configuration) == ESP_OK;
}

static bool set_level(void *context, uint32_t level) {
	const pwm_esp_context_t *esp_context = context;
	if (esp_context == NULL) {
		return false;
	}

	return ledc_set_duty_and_update(esp_context->speed_mode, esp_context->channel, level, 0U) == ESP_OK;
}

static bool set_frequency(void *context, uint32_t frequency_hertz) {
	const pwm_esp_context_t *esp_context = context;
	if (esp_context == NULL || frequency_hertz == 0U) {
		return false;
	}
	if (ledc_set_freq(esp_context->speed_mode, esp_context->timer, frequency_hertz) != ESP_OK) {
		return false;
	}
	return true;
}

static bool stop(void *context, bool idle_level) {
	const pwm_esp_context_t *esp_context = context;
	if (esp_context == NULL) {
		return false;
	}
	if (ledc_stop(esp_context->speed_mode, esp_context->channel, idle_level ? 1U : 0U) != ESP_OK) {
		return false;
	}
	return true;
}

pwm_adapter_t pwm_esp_create(pwm_esp_context_t *context, gpio_num_t gpio_number) {
	if (context == NULL) {
		return (pwm_adapter_t){0};
	}

	memset(context, 0, sizeof(*context));
	context->gpio_number = gpio_number;
	context->speed_mode = LEDC_LOW_SPEED_MODE;
	context->timer = LEDC_TIMER_0;
	context->channel = LEDC_CHANNEL_0;
	context->clock_source = LEDC_AUTO_CLK;

	return (pwm_adapter_t){
		.context = context, 
		.initialize = initialize, 
		.set_frequency = set_frequency, 
		.set_level = set_level, 
		.stop = stop};
}

