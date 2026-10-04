#pragma once

#include "volk_core/input/button_state_graph.h"

/* This belongs to the example/project, not to the reusable button module. */
typedef struct double_click_context_t {
	uint32_t click_window_milliseconds;
	uint32_t wait_started_milliseconds;
} double_click_context_t;

typedef enum double_click_event_t { BUTTON_EVENT_SINGLE_CLICK = BUTTON_CUSTOM_ID_START, BUTTON_EVENT_DOUBLE_CLICK } double_click_event_t;

button_state_graph_t double_click_config_create(void);
