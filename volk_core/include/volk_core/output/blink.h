#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <driver/gpio.h>
#include <esp_err.h>
#include "volk_core/system/logger.h"
#include "volk_core/timing/async_delay.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum blink_state_t
{
    DISABLED = 0,
    ENABLED
} blink_state_t;

typedef struct blink_config_t
{
    async_delay_t* async_delay;
    gpio_num_t gpio_number;
    uint32_t active_level;
    logger_t* logger;
    bool enable_logs;
} blink_config_t;

typedef struct blink_t blink_t;

typedef struct blink_methods_t
{
    esp_err_t (*once)(blink_t* blink, uint64_t on_milliseconds);
    esp_err_t (*repeat)(blink_t* blink, uint32_t repeat_count, uint64_t on_milliseconds, uint64_t off_milliseconds);
    esp_err_t (*loop)(blink_t* blink, uint64_t on_milliseconds, uint64_t off_milliseconds);
    esp_err_t (*stop)(blink_t* blink);
    esp_err_t (*set_state)(blink_t* blink, blink_state_t state);
    blink_state_t (*get_state)(const blink_t* blink);
    bool (*is_running)(const blink_t* blink);
} blink_methods_t;

struct blink_t
{
    const blink_methods_t* methods;
    blink_config_t configuration;
    blink_state_t current_state;
    uint64_t on_milliseconds;
    uint64_t off_milliseconds;
    subscription_id_t delay_subscription_id;
    uint32_t completed_blink_count;
    uint32_t target_blink_count;
    bool initialized;
};

esp_err_t blink_init(blink_t* blink, const blink_config_t* configuration);
esp_err_t blink_once(blink_t* blink, uint64_t on_milliseconds);
esp_err_t blink_repeat(blink_t* blink, uint32_t repeat_count, uint64_t on_milliseconds, uint64_t off_milliseconds);
esp_err_t blink_loop(blink_t* blink, uint64_t on_milliseconds, uint64_t off_milliseconds);
esp_err_t blink_stop(blink_t* blink);
esp_err_t blink_set_state(blink_t* blink, blink_state_t state);
blink_state_t blink_get_state(const blink_t* blink);
bool blink_is_running(const blink_t* blink);

#ifdef __cplusplus
}
#endif
