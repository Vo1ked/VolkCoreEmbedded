#pragma once

#include "volk_core/input/button_state.h"
#include <stddef.h>

typedef struct button_state_graph_t {
	const button_state_t *const *states;
	size_t state_count;
	const button_state_transition_t *transitions;
	size_t transition_count;
	button_state_id_t start_state_id;
	bool (*validate_context)(const button_state_context_t *context);
	void (*reset_context)(button_state_context_t *context);
} button_state_graph_t;

#ifdef __cplusplus
extern "C" {
#endif
bool button_state_graph_validate(const button_state_graph_t *graph);
const button_state_t *button_state_graph_find_state(const button_state_graph_t *graph, button_state_id_t id);
#ifdef __cplusplus
}
#endif
