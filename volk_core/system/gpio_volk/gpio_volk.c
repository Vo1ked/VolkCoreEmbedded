#include "volk_core/system/gpio_volk.h"

#include <string.h>

static bool is_valid_settings(const gpio_settings_t* settings)
{
    if (settings == NULL || settings->adapter.initialize == NULL)
    {
        return false;
    }

    if (settings->direction != GPIO_DIRECTION_INPUT && settings->direction != GPIO_DIRECTION_OUTPUT)
    {
        return false;
    }

    if ((settings->direction == GPIO_DIRECTION_INPUT && settings->adapter.read == NULL) ||
        (settings->direction == GPIO_DIRECTION_OUTPUT && settings->adapter.write == NULL))
    {
        return false;
    }

    return settings->pull == GPIO_PULL_NONE ||
        settings->pull == GPIO_PULL_UP ||
        settings->pull == GPIO_PULL_DOWN;
}

bool gpio_init(gpio_t* gpio, const gpio_settings_t* settings)
{
    if (gpio == NULL || !is_valid_settings(settings))
    {
        return false;
    }

    memset(gpio, 0, sizeof(*gpio));
    gpio->settings = *settings;

    if (!gpio->settings.adapter.initialize(
            gpio->settings.adapter.context,
            gpio->settings.direction,
            gpio->settings.pull))
    {
        return false;
    }

    gpio->initialized = true;
    return true;
}

bool gpio_write(gpio_t* gpio, bool level)
{
    if (gpio == NULL || !gpio->initialized || gpio->settings.direction != GPIO_DIRECTION_OUTPUT ||
        gpio->settings.adapter.write == NULL)
    {
        return false;
    }

    return gpio->settings.adapter.write(gpio->settings.adapter.context, level);
}

bool gpio_read(const gpio_t* gpio, bool* level)
{
    if (gpio == NULL || !gpio->initialized || level == NULL || gpio->settings.adapter.read == NULL)
    {
        return false;
    }

    return gpio->settings.adapter.read(gpio->settings.adapter.context, level);
}
