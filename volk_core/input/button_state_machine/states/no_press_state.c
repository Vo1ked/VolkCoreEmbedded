#include "volk_core/input/states/no_press_state.h"
#include "volk_core/input/button_state_machine.h"

static void tick(button_state_machine_t *button, void *context, uint32_t now_milliseconds) {
(void)context;
(void)now_milliseconds;
if (button_state_machine_is_pressed(button)) { button_state_machine_request_transition(button, BUTTON_EVENT_PRESSED); }
}
const button_state_t button_no_press_state = {.id = BUTTON_STATE_IDLE, .name = "No Press",  .tick = tick,};
