#include "volk_core/timing/time_counter_stm.h"

#include <stddef.h>

#include "stm32f4xx_hal.h"

static uint64_t get_stm_tick_milliseconds(void *context) {
	time_counter_stm_context_t *counter_context = context;
	if (counter_context == NULL) {
		return 0U;
	}

	const uint32_t current_tick_milliseconds = HAL_GetTick();
	if (!counter_context->initialized) {
		counter_context->previous_tick_milliseconds = current_tick_milliseconds;
		counter_context->elapsed_milliseconds = current_tick_milliseconds;
		counter_context->initialized = true;
		return counter_context->elapsed_milliseconds;
	}

	counter_context->elapsed_milliseconds += (uint32_t)(current_tick_milliseconds - counter_context->previous_tick_milliseconds);
	counter_context->previous_tick_milliseconds = current_tick_milliseconds;
	return counter_context->elapsed_milliseconds;
}

void time_counter_stm_context_init(time_counter_stm_context_t *context) {
	if (context == NULL) {
		return;
	}

	context->previous_tick_milliseconds = 0U;
	context->elapsed_milliseconds = 0U;
	context->initialized = false;
}

time_counter_t time_counter_stm_create(time_counter_stm_context_t *context) {
	if (context == NULL) {
		return (time_counter_t){.context = NULL, .get_milliseconds = NULL};
	}

	time_counter_stm_context_init(context);
	return (time_counter_t){.context = context, .get_milliseconds = get_stm_tick_milliseconds};
}
