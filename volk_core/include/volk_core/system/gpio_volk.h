#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum gpio_direction_t
{
    GPIO_DIRECTION_INPUT = 0,
    GPIO_DIRECTION_OUTPUT
} gpio_direction_t;

typedef enum gpio_pull_t
{
    GPIO_PULL_NONE = 0,
    GPIO_PULL_UP,
    GPIO_PULL_DOWN
} gpio_pull_t;

typedef bool (*gpio_initialize_callback_t)(void* context, gpio_direction_t direction, gpio_pull_t pull);
typedef bool (*gpio_write_callback_t)(void* context, bool level);
typedef bool (*gpio_read_callback_t)(void* context, bool* level);

typedef struct gpio_adapter_t
{
    void* context;
    gpio_initialize_callback_t initialize;
    gpio_write_callback_t write;
    gpio_read_callback_t read;
} gpio_adapter_t;

typedef struct gpio_settings_t
{
    gpio_adapter_t adapter;
    gpio_direction_t direction;
    gpio_pull_t pull;
} gpio_settings_t;

typedef struct gpio_t
{
    gpio_settings_t settings;
    bool initialized;
} gpio_t;

bool gpio_init(gpio_t* gpio, const gpio_settings_t* settings);
bool gpio_write(gpio_t* gpio, bool level);
bool gpio_read(const gpio_t* gpio, bool* level);

#ifdef __cplusplus
}
#endif
