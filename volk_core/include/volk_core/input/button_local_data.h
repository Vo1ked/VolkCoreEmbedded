#pragma once
#include "volk_core/input/button_state_types.h"
#include <stdbool.h>

typedef struct button_local_data_t {
	uint32_t total_click_count;
	uint32_t last_click_start_milliseconds;
	uint32_t raw_changed_milliseconds;
	uint32_t pressed_since_milliseconds;
	uint32_t released_since_milliseconds;
	uint32_t last_press_duration_milliseconds;
	button_state_id_t resume_state_id;
	button_event_id_t release_event_id;
	bool raw_pressed;
	bool pressed;
} button_local_data_t;
