#include "volk_core/timing/time_counter_esp.h"

#include <stddef.h>

#include <esp_timer.h>

static uint64_t get_esp_timer_milliseconds(void *context) {
	(void)context;
	return (uint64_t)(esp_timer_get_time() / 1000LL);
}

time_counter_t time_counter_esp_create(void) { return (time_counter_t){.context = NULL, .get_milliseconds = get_esp_timer_milliseconds}; }
