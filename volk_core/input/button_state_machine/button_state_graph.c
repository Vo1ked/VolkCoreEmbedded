#include "volk_core/input/button_state_graph.h"

const button_state_t *button_state_graph_find_state(const button_state_graph_t *graph, button_state_id_t id) {
	for (size_t i = 0; i < graph->state_count; ++i) {
		if (graph->states[i] != NULL && graph->states[i]->id == id) {
			return graph->states[i];
		}
	}
	return NULL;
}

bool button_state_graph_validate(const button_state_graph_t *graph) {
	if (graph->states == NULL || graph->state_count == 0U || graph->state_count > UINT16_MAX || (graph->transition_count > 0U && graph->transitions == NULL)) {
		return false;
	}
	for (size_t i = 0; i < graph->state_count; ++i) {
		if (graph->states[i] == NULL || graph->states[i]->id == BUTTON_STATE_ID_INVALID) {
			return false;
		}
		for (size_t j = 0; j < i; ++j) {
			if (graph->states[i]->id == graph->states[j]->id) {
				return false;
			}
		}
	}
	if (button_state_graph_find_state(graph, graph->start_state_id) == NULL) {
		return false;
	}
	for (size_t i = 0; i < graph->transition_count; ++i) {
		const button_state_transition_t *entry = &graph->transitions[i];
		if (entry->event_id == BUTTON_EVENT_ID_INVALID || button_state_graph_find_state(graph, entry->source_state_id) == NULL || button_state_graph_find_state(graph, entry->target_state_id) == NULL) {
			return false;
		}
		for (size_t j = 0; j < i; ++j) {
			if (entry->source_state_id == graph->transitions[j].source_state_id && entry->event_id == graph->transitions[j].event_id) {
				return false;
			}
		}
	}
	return true;
}
