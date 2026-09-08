#pragma once

#include <stdint.h>

#include "stm32f4xx_hal.h"
#include "volk_core/system/gpio_volk.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct gpio_stm_context_t
{
    GPIO_TypeDef* port;
    uint16_t pin;
} gpio_stm_context_t;

gpio_adapter_t gpio_stm_create(gpio_stm_context_t* context, GPIO_TypeDef* port, uint16_t pin);

#ifdef __cplusplus
}
#endif
