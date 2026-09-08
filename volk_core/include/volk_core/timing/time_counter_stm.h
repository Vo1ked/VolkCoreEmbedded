#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/timing/time_counter.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct time_counter_stm_context_t {
	uint32_t previous_tick_milliseconds;
	uint64_t elapsed_milliseconds;
	bool initialized;
} time_counter_stm_context_t;

void time_counter_stm_context_init(time_counter_stm_context_t *context);
time_counter_t time_counter_stm_create(time_counter_stm_context_t *context);

#ifdef __cplusplus
}
#endif
