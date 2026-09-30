#include "volk_core/input/button_esp.h"

#include <stddef.h>

#include "volk_core/timing/time_counter_esp.h"

button_adapter_t button_esp_create(button_esp_context_t *context, gpio_num_t pin) {
	if (context == NULL || !GPIO_IS_VALID_GPIO(pin)) {
		return (button_adapter_t){0};
	}
	return (button_adapter_t){.gpio = gpio_esp_create(&context->gpio, pin), .time_counter = time_counter_esp_create()};
}
