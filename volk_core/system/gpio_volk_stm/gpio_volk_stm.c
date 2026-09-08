#include "volk_core/system/gpio_volk_stm.h"

#include <stddef.h>

static bool initialize(void* context, gpio_direction_t direction, gpio_pull_t pull)
{
    gpio_stm_context_t* gpio_context = (gpio_stm_context_t*)context;
    if (gpio_context == NULL || gpio_context->port == NULL || gpio_context->pin == 0U)
    {
        return false;
    }

    GPIO_InitTypeDef configuration = {0};
    configuration.Pin = gpio_context->pin;
    configuration.Mode = direction == GPIO_DIRECTION_OUTPUT ? GPIO_MODE_OUTPUT_PP : GPIO_MODE_INPUT;
    configuration.Pull = pull == GPIO_PULL_UP
        ? GPIO_PULLUP
        : (pull == GPIO_PULL_DOWN ? GPIO_PULLDOWN : GPIO_NOPULL);
    configuration.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(gpio_context->port, &configuration);
    return true;
}

static bool write(void* context, bool level)
{
    gpio_stm_context_t* gpio_context = (gpio_stm_context_t*)context;
    if (gpio_context == NULL || gpio_context->port == NULL || gpio_context->pin == 0U)
    {
        return false;
    }

    HAL_GPIO_WritePin(gpio_context->port, gpio_context->pin, level ? GPIO_PIN_SET : GPIO_PIN_RESET);
    return true;
}

static bool read(void* context, bool* level)
{
    gpio_stm_context_t* gpio_context = (gpio_stm_context_t*)context;
    if (gpio_context == NULL || gpio_context->port == NULL || gpio_context->pin == 0U || level == NULL)
    {
        return false;
    }

    *level = HAL_GPIO_ReadPin(gpio_context->port, gpio_context->pin) == GPIO_PIN_SET;
    return true;
}

gpio_adapter_t gpio_stm_create(gpio_stm_context_t* context, GPIO_TypeDef* port, uint16_t pin)
{
    if (context == NULL || port == NULL || pin == 0U)
    {
        return (gpio_adapter_t){0};
    }

    context->port = port;
    context->pin = pin;
    return (gpio_adapter_t){
        .context = context,
        .initialize = initialize,
        .write = write,
        .read = read
    };
}
