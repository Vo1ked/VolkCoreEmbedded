#include "volk_core/system/gpio_volk_esp.h"

#include <stddef.h>
#include <stdint.h>

static bool initialize(void* context, gpio_direction_t direction, gpio_pull_t pull)
{
    gpio_esp_context_t* gpio_context = (gpio_esp_context_t*)context;
    if (gpio_context == NULL || !GPIO_IS_VALID_GPIO(gpio_context->pin))
    {
        return false;
    }

    if (direction == GPIO_DIRECTION_OUTPUT && !GPIO_IS_VALID_OUTPUT_GPIO(gpio_context->pin))
    {
        return false;
    }

    const gpio_config_t configuration = {
        .pin_bit_mask = 1ULL << (uint32_t)gpio_context->pin,
        .mode = direction == GPIO_DIRECTION_OUTPUT ? GPIO_MODE_OUTPUT : GPIO_MODE_INPUT,
        .pull_up_en = pull == GPIO_PULL_UP ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = pull == GPIO_PULL_DOWN ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    return gpio_config(&configuration) == ESP_OK;
}

static bool write(void* context, bool level)
{
    gpio_esp_context_t* gpio_context = (gpio_esp_context_t*)context;
    if (gpio_context == NULL || !GPIO_IS_VALID_OUTPUT_GPIO(gpio_context->pin))
    {
        return false;
    }

    return gpio_set_level(gpio_context->pin, level ? 1U : 0U) == ESP_OK;
}

static bool read(void* context, bool* level)
{
    gpio_esp_context_t* gpio_context = (gpio_esp_context_t*)context;
    if (gpio_context == NULL || level == NULL || !GPIO_IS_VALID_GPIO(gpio_context->pin))
    {
        return false;
    }

    *level = gpio_get_level(gpio_context->pin) != 0;
    return true;
}

gpio_adapter_t gpio_esp_create(gpio_esp_context_t* context, gpio_num_t pin)
{
    if (context == NULL)
    {
        return (gpio_adapter_t){0};
    }

    context->pin = pin;
    return (gpio_adapter_t){
        .context = context,
        .initialize = initialize,
        .write = write,
        .read = read
    };
}
