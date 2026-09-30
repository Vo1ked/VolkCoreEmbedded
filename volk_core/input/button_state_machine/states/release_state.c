#include "volk_core/input/states/release_state.h"
#include "volk_core/input/button_state_machine.h"
static void enter(button_state_machine_t *button, void *context) {
(void)context;
button_state_machine_request_transition(button, BUTTON_EVENT_COMPLETED);
}

const button_state_t button_release_state = {.id = BUTTON_STATE_RELEASE, .name = "Release", .enter = enter, };
