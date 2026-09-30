#include "volk_core/input/states/start_press_state.h"
#include "volk_core/input/button_state_machine.h"
static void enter(button_state_machine_t *button, void *context) {
(void)context;
if (button->local_data.total_click_count != UINT32_MAX) { ++button->local_data.total_click_count; }
button->local_data.last_click_start_milliseconds = button_state_machine_get_milliseconds(button);
button_state_machine_request_transition(button, BUTTON_EVENT_COMPLETED);
}

const button_state_t button_start_press_state = {.id = BUTTON_STATE_START_PRESS, .name = "Start Press", .enter = enter, };
