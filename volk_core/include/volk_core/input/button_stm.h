#pragma once

#include "volk_core/input/button_state_machine.h"
#include "volk_core/system/gpio_volk_stm.h"
#include "volk_core/timing/time_counter_stm.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct button_stm_context_t {
	gpio_stm_context_t gpio;
	time_counter_stm_context_t time_counter;
	button_edge_queue_t edges;
	button_sample_t default_edges[32];
	gpio_pull_t pull;
	bool active;
} button_stm_context_t;

/* STM32F4 HAL. Enable the GPIO port clock before init; pass one GPIO_PIN_x mask.
 * HAL_GetTick must advance normally. Configure NVIC and forward the matching
 * HAL_GPIO_EXTI_Callback to button_stm_on_exti(). Do not share the EXTI line. */
button_adapter_t button_stm_create(button_stm_context_t *context, GPIO_TypeDef *port, uint16_t pin);
void button_stm_on_exti(button_stm_context_t *context, uint16_t pin);

#ifdef __cplusplus
}
#endif
