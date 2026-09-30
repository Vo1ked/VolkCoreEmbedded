#include "volk_core/input/states/long_press_state.h"
#include "volk_core/input/button_state_machine.h"

static void tick(button_state_machine_t *button, void *context, uint32_t now_milliseconds) {
(void)context;
(void)now_milliseconds;
const bool pressed = button_state_machine_is_pressed(button);
const uint32_t duration = button_state_machine_get_press_duration(button);
if (duration >= button->configuration.long_press_milliseconds && (button_state_machine_is_raw_pressed(button) || !pressed)) { button_state_machine_request_transition(button, BUTTON_EVENT_LONG_PRESS); }
else if (!pressed) { button_state_machine_request_transition(button, BUTTON_EVENT_SHORT_PRESS); }
}
const button_state_t button_long_press_state = {.id = BUTTON_STATE_WAIT_LONG_PRESS, .name = "Long Press",  .tick = tick,};
