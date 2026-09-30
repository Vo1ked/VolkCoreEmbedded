#pragma once

#include <stddef.h>
#include "volk_core/input/button_state.h"

typedef struct button_state_graph_t {
	const button_state_t *const *states;
	size_t state_count;
	const button_state_transition_t *transitions;
	size_t transition_count;
	button_state_id_t start_state_id;
} button_state_graph_t;
