#include "volk_core/input/button_stm.h"

#include <stddef.h>

button_adapter_t button_stm_create(button_stm_context_t *context, GPIO_TypeDef *port, uint16_t pin) {
	if (context == NULL || port == NULL || pin == 0U || (pin & (pin - 1U)) != 0U) {
		return (button_adapter_t){0};
	}
	return (button_adapter_t){.gpio = gpio_stm_create(&context->gpio, port, pin), .time_counter = time_counter_stm_create(&context->time_counter)};
}
