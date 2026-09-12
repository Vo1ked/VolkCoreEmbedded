#include "volk_core/output/pwm.h"

#include <stddef.h>
#include <string.h>

static bool is_valid_configuration(const pwm_config_t *configuration) {
	return configuration != NULL && configuration->adapter.initialize != NULL 
	&& configuration->adapter.set_frequency != NULL && configuration->adapter.set_level != NULL 
	&& configuration->adapter.stop != NULL && configuration->frequency_hertz > 0U 
	&& configuration->duty_resolution_bits > 0U && configuration->duty_resolution_bits < 32U;
}

pwm_config_t pwm_default_configuration(pwm_adapter_t adapter) { 
	return (pwm_config_t){.adapter = adapter, .frequency_hertz = 1000U, .duty_resolution_bits = 8U, .output_invert = false}; }

bool pwm_init(pwm_t *pwm, const pwm_config_t *configuration) {
	if (pwm == NULL || !is_valid_configuration(configuration)) {
		return false;
	}

	memset(pwm, 0, sizeof(*pwm));
	pwm->configuration = *configuration;
	pwm->maximum_level = (uint32_t)((1ULL << configuration->duty_resolution_bits) - 1ULL);

	if (!pwm->configuration.adapter.initialize(pwm->configuration.adapter.context, pwm->configuration.frequency_hertz, pwm->configuration.duty_resolution_bits, pwm->configuration.output_invert)) {
		return false;
	}

	pwm->initialized = true;
	return true;
}

bool pwm_set_frequency(pwm_t *pwm, uint32_t frequency_hertz) {
	if (pwm == NULL || !pwm->initialized || frequency_hertz == 0U) {
		return false;
	}

	if (!pwm->configuration.adapter.set_frequency(pwm->configuration.adapter.context, frequency_hertz)) {
		return false;
	}

	pwm->configuration.frequency_hertz = frequency_hertz;
	return true;
}

bool pwm_set_level(pwm_t *pwm, uint32_t level) {
	if (pwm == NULL || !pwm->initialized || level > pwm->maximum_level) {
		return false;
	}

	if (!pwm->configuration.adapter.set_level(pwm->configuration.adapter.context, level)) {
		return false;
	}

	pwm->current_level = level;
	return true;
}

bool pwm_stop(pwm_t *pwm, bool idle_level) {
	if (pwm == NULL || !pwm->initialized) {
		return false;
	}

	if (!pwm->configuration.adapter.stop(pwm->configuration.adapter.context, idle_level)) {
		return false;
	}

	pwm->current_level = 0U;
	return true;
}

uint32_t pwm_get_level(const pwm_t *pwm) { return pwm == NULL ? 0U : pwm->current_level; }

uint32_t pwm_get_maximum_level(const pwm_t *pwm) { return pwm == NULL ? 0U : pwm->maximum_level; }
