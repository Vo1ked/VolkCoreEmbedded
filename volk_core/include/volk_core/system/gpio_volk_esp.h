#pragma once

#include <driver/gpio.h>

#include "volk_core/system/gpio_volk.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct gpio_esp_context_t
{
    gpio_num_t pin;
} gpio_esp_context_t;

gpio_adapter_t gpio_esp_create(gpio_esp_context_t* context, gpio_num_t pin);

#ifdef __cplusplus
}
#endif
