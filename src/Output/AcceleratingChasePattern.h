#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <driver/gpio.h>
#include <esp_err.h>
#include <Timing/TimeCounter.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum accelerating_chase_pattern_state_t
{
    ACCELERATING_CHASE_PATTERN_STATE_SHOW_ALL = 0,
    ACCELERATING_CHASE_PATTERN_STATE_HIDE_ALL,
    ACCELERATING_CHASE_PATTERN_STATE_CHASE,
    ACCELERATING_CHASE_PATTERN_STATE_RESTART
} accelerating_chase_pattern_state_t;

typedef struct accelerating_chase_pattern_config_t
{
    const gpio_num_t* gpio_numbers;
    size_t gpio_count;
    time_counter_t time_counter;
    uint64_t start_interval_milliseconds;
    uint64_t interval_decrement_milliseconds;
    uint64_t speed_division_threshold_milliseconds;
    uint32_t speed_divider;
    uint32_t active_level;
} accelerating_chase_pattern_config_t;

typedef struct accelerating_chase_pattern_t accelerating_chase_pattern_t;

typedef struct accelerating_chase_pattern_methods_t
{
    esp_err_t (*tick)(accelerating_chase_pattern_t* pattern);
    esp_err_t (*reset)(accelerating_chase_pattern_t* pattern);
    accelerating_chase_pattern_state_t (*get_state)(const accelerating_chase_pattern_t* pattern);
} accelerating_chase_pattern_methods_t;

struct accelerating_chase_pattern_t
{
    const accelerating_chase_pattern_methods_t* methods;
    accelerating_chase_pattern_config_t configuration;
    accelerating_chase_pattern_state_t current_state;
    uint64_t current_interval_milliseconds;
    uint64_t last_update_time_milliseconds;
    size_t current_gpio_index;
    bool initialized;
};

esp_err_t accelerating_chase_pattern_init(
    accelerating_chase_pattern_t* pattern,
    const accelerating_chase_pattern_config_t* configuration);
esp_err_t accelerating_chase_pattern_tick(accelerating_chase_pattern_t* pattern);
esp_err_t accelerating_chase_pattern_reset(accelerating_chase_pattern_t* pattern);
accelerating_chase_pattern_state_t accelerating_chase_pattern_get_state(const accelerating_chase_pattern_t* pattern);

#ifdef __cplusplus
}
#endif
