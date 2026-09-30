#pragma once
#include <stdint.h>

typedef struct button_local_data_t {
	uint32_t total_click_count;
	uint32_t last_click_start_milliseconds;
} button_local_data_t;
