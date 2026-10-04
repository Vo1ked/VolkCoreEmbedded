#include "volk_core/input/button_input.h"

static button_result_t poll_sample(button_input_t *input, button_sample_t *sample) {
	if (!gpio_read(&input->gpio, &sample->level)) {
		return BUTTON_RESULT_IO_ERROR;
	}
	sample->milliseconds = (uint32_t)input->adapter.time_counter.get_milliseconds(input->adapter.time_counter.context);
	return BUTTON_RESULT_OK;
}

button_result_t button_input_init(button_input_t *input, button_adapter_t adapter, gpio_pull_t pull, bool use_interrupts) {
	if (input == NULL || adapter.gpio.initialize == NULL || adapter.gpio.read == NULL || adapter.time_counter.get_milliseconds == NULL) {
		return BUTTON_RESULT_INVALID_ARGUMENT;
	}
	if (pull != GPIO_PULL_NONE && pull != GPIO_PULL_UP && pull != GPIO_PULL_DOWN) {
		return BUTTON_RESULT_INVALID_ARGUMENT;
	}
	if (use_interrupts && (adapter.start_interrupts == NULL || adapter.stop_interrupts == NULL || adapter.read_sample == NULL)) {
		return BUTTON_RESULT_INVALID_ARGUMENT;
	}
	const gpio_settings_t settings = {.adapter = adapter.gpio, .direction = GPIO_DIRECTION_INPUT, .pull = pull};
	*input = (button_input_t){.adapter = adapter, .pull = pull, .use_interrupts = use_interrupts};
	return gpio_init(&input->gpio, &settings) ? BUTTON_RESULT_OK : BUTTON_RESULT_IO_ERROR;
}

button_result_t button_input_start(button_input_t *input, button_sample_t *initial) {
	if (input->interrupts_started) {
		return BUTTON_RESULT_INVALID_STATE;
	}
	button_result_t result;
	if (input->use_interrupts) {
		result = input->adapter.start_interrupts(input->adapter.interrupt_context, input->pull, initial);
		input->interrupts_started = result == BUTTON_RESULT_OK;
	} else {
		result = poll_sample(input, initial);
	}
	if (result == BUTTON_RESULT_OK) {
		input->last_sample_milliseconds = initial->milliseconds;
		input->last_sample = *initial;
	}
	return result;
}

button_result_t button_input_stop(button_input_t *input) {
	if (!input->interrupts_started) {
		return BUTTON_RESULT_OK;
	}
	const button_result_t result = input->adapter.stop_interrupts(input->adapter.interrupt_context);
	if (result == BUTTON_RESULT_OK) {
		input->interrupts_started = false;
	}
	return result;
}

button_result_t button_input_read(button_input_t *input, button_sample_t *sample, bool *is_edge) {
	*is_edge = false;
	const button_result_t result = input->use_interrupts ? input->adapter.read_sample(input->adapter.interrupt_context, sample, is_edge) : poll_sample(input, sample);
	if (result != BUTTON_RESULT_OK) {
		return result;
	}
	/* Wrap is valid; backwards timestamps or gaps over 24.8 days are not. */
	if ((uint32_t)(sample->milliseconds - input->last_sample_milliseconds) > INT32_MAX) {
		return BUTTON_RESULT_IO_ERROR;
	}
	input->last_sample_milliseconds = sample->milliseconds;
	return BUTTON_RESULT_OK;
}

button_result_t button_input_process(button_input_t *input, size_t maximum_samples, void *context, button_result_t (*on_sample)(void *context, button_sample_t sample)) {
	for (size_t i = 0; i < maximum_samples; ++i) {
		button_sample_t sample = {0};
		bool is_edge = false;
		button_result_t result = button_input_read(input, &sample, &is_edge);
		if (result != BUTTON_RESULT_OK) {
			return result;
		}
		/* Advance time with the preceding level before publishing the next one.
		 * This preserves chronological ordering when replaying queued edges. */
		input->last_sample.milliseconds = sample.milliseconds;
		result = on_sample(context, input->last_sample);
		if (result != BUTTON_RESULT_OK) {
			return result;
		}
		input->last_sample = sample;
		result = on_sample(context, sample);
		if (result != BUTTON_RESULT_OK || !is_edge) {
			return result;
		}
	}
	return BUTTON_RESULT_OK;
}
