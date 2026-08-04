#include <Output/AcceleratingChasePattern.h>
#include <Output/AcceleratingChasePattern.hpp>

#include <string.h>

namespace
{
uint32_t get_inactive_level(const accelerating_chase_pattern_t* pattern)
{
    return pattern->configuration.active_level == 0U ? 1U : 0U;
}

esp_err_t set_all_outputs(const accelerating_chase_pattern_t* pattern, uint32_t level)
{
    for (size_t i = 0U; i < pattern->configuration.gpio_count; i++)
    {
        const esp_err_t result = gpio_set_level(pattern->configuration.gpio_numbers[i], level);
        if (result != ESP_OK)
        {
            return result;
        }
    }

    return ESP_OK;
}

esp_err_t show_all(const accelerating_chase_pattern_t* pattern)
{
    return set_all_outputs(pattern, pattern->configuration.active_level);
}

esp_err_t hide_all(const accelerating_chase_pattern_t* pattern)
{
    return set_all_outputs(pattern, get_inactive_level(pattern));
}

esp_err_t change_output(accelerating_chase_pattern_t* pattern)
{
    const size_t previous_gpio_index = pattern->current_gpio_index == 0U
        ? pattern->configuration.gpio_count - 1U
        : pattern->current_gpio_index - 1U;

    esp_err_t result = gpio_set_level(
        pattern->configuration.gpio_numbers[previous_gpio_index],
        get_inactive_level(pattern));
    if (result != ESP_OK)
    {
        return result;
    }

    result = gpio_set_level(
        pattern->configuration.gpio_numbers[pattern->current_gpio_index],
        pattern->configuration.active_level);
    if (result != ESP_OK)
    {
        return result;
    }

    pattern->current_gpio_index++;
    if (pattern->current_gpio_index < pattern->configuration.gpio_count)
    {
        return ESP_OK;
    }

    pattern->current_gpio_index = 0U;
    uint64_t interval_decrement = pattern->configuration.interval_decrement_milliseconds;

    if (pattern->current_interval_milliseconds <= pattern->configuration.speed_division_threshold_milliseconds)
    {
        interval_decrement /= pattern->configuration.speed_divider;
        if (interval_decrement == 0U)
        {
            interval_decrement = 1U;
        }
    }

    pattern->current_interval_milliseconds = interval_decrement >= pattern->current_interval_milliseconds
        ? 0U
        : pattern->current_interval_milliseconds - interval_decrement;
    return ESP_OK;
}

esp_err_t run_state(accelerating_chase_pattern_t* pattern)
{
    switch (pattern->current_state)
    {
        case ACCELERATING_CHASE_PATTERN_STATE_SHOW_ALL:
        {
            const esp_err_t result = show_all(pattern);
            if (result != ESP_OK)
            {
                return result;
            }

            pattern->current_interval_milliseconds = pattern->configuration.start_interval_milliseconds;
            pattern->current_state = ACCELERATING_CHASE_PATTERN_STATE_HIDE_ALL;
            return ESP_OK;
        }
        case ACCELERATING_CHASE_PATTERN_STATE_HIDE_ALL:
        {
            const esp_err_t result = hide_all(pattern);
            if (result != ESP_OK)
            {
                return result;
            }

            pattern->current_interval_milliseconds = pattern->configuration.start_interval_milliseconds;
            pattern->current_state = ACCELERATING_CHASE_PATTERN_STATE_CHASE;
            return ESP_OK;
        }
        case ACCELERATING_CHASE_PATTERN_STATE_CHASE:
        {
            if (pattern->current_interval_milliseconds == 0U)
            {
                pattern->current_state = ACCELERATING_CHASE_PATTERN_STATE_RESTART;
                return ESP_OK;
            }

            return change_output(pattern);
        }
        case ACCELERATING_CHASE_PATTERN_STATE_RESTART:
        {
            pattern->current_interval_milliseconds = pattern->configuration.start_interval_milliseconds;
            pattern->current_gpio_index = 0U;
            pattern->current_state = ACCELERATING_CHASE_PATTERN_STATE_SHOW_ALL;
            return ESP_OK;
        }
        default:
            return ESP_ERR_INVALID_STATE;
    }
}

const accelerating_chase_pattern_methods_t accelerating_chase_pattern_methods = {
    accelerating_chase_pattern_tick,
    accelerating_chase_pattern_reset,
    accelerating_chase_pattern_get_state
};
}

extern "C" esp_err_t accelerating_chase_pattern_init(
    accelerating_chase_pattern_t* pattern,
    const accelerating_chase_pattern_config_t* configuration)
{
    if (pattern == nullptr || configuration == nullptr || configuration->gpio_numbers == nullptr ||
        configuration->gpio_count == 0U || configuration->time_counter.get_milliseconds == nullptr ||
        configuration->start_interval_milliseconds == 0U || configuration->interval_decrement_milliseconds == 0U ||
        configuration->speed_divider == 0U || configuration->active_level > 1U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    uint64_t gpio_bit_mask = 0U;
    for (size_t i = 0U; i < configuration->gpio_count; i++)
    {
        if (!GPIO_IS_VALID_OUTPUT_GPIO(configuration->gpio_numbers[i]))
        {
            return ESP_ERR_INVALID_ARG;
        }

        gpio_bit_mask |= 1ULL << static_cast<uint32_t>(configuration->gpio_numbers[i]);
    }

    memset(pattern, 0, sizeof(*pattern));
    pattern->methods = &accelerating_chase_pattern_methods;
    pattern->configuration = *configuration;

    gpio_config_t gpio_configuration = {};
    gpio_configuration.pin_bit_mask = gpio_bit_mask;
    gpio_configuration.mode = GPIO_MODE_OUTPUT;
    gpio_configuration.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_configuration.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_configuration.intr_type = GPIO_INTR_DISABLE;

    const esp_err_t configuration_result = gpio_config(&gpio_configuration);
    if (configuration_result != ESP_OK)
    {
        return configuration_result;
    }

    pattern->initialized = true;
    return accelerating_chase_pattern_reset(pattern);
}

extern "C" esp_err_t accelerating_chase_pattern_tick(accelerating_chase_pattern_t* pattern)
{
    if (pattern == nullptr || !pattern->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const uint64_t current_time_milliseconds = pattern->configuration.time_counter.get_milliseconds(
        pattern->configuration.time_counter.context);
    const uint64_t elapsed_time_milliseconds = current_time_milliseconds - pattern->last_update_time_milliseconds;

    if (elapsed_time_milliseconds < pattern->current_interval_milliseconds)
    {
        return ESP_OK;
    }

    pattern->last_update_time_milliseconds = current_time_milliseconds;
    return run_state(pattern);
}

extern "C" esp_err_t accelerating_chase_pattern_reset(accelerating_chase_pattern_t* pattern)
{
    if (pattern == nullptr || !pattern->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t result = hide_all(pattern);
    if (result != ESP_OK)
    {
        return result;
    }

    pattern->current_state = ACCELERATING_CHASE_PATTERN_STATE_SHOW_ALL;
    pattern->current_interval_milliseconds = pattern->configuration.start_interval_milliseconds;
    pattern->current_gpio_index = 0U;
    pattern->last_update_time_milliseconds = pattern->configuration.time_counter.get_milliseconds(
        pattern->configuration.time_counter.context);
    return ESP_OK;
}

extern "C" accelerating_chase_pattern_state_t accelerating_chase_pattern_get_state(
    const accelerating_chase_pattern_t* pattern)
{
    return pattern == nullptr ? ACCELERATING_CHASE_PATTERN_STATE_SHOW_ALL : pattern->current_state;
}

AcceleratingChasePattern::AcceleratingChasePattern(const accelerating_chase_pattern_config_t& configuration)
{
    initialization_result_value = accelerating_chase_pattern_init(&native_instance, &configuration);
}

AcceleratingChasePattern::~AcceleratingChasePattern()
{
    if (initialization_result_value == ESP_OK)
    {
        hide_all(&native_instance);
    }
}

esp_err_t AcceleratingChasePattern::tick()
{
    return accelerating_chase_pattern_tick(&native_instance);
}

esp_err_t AcceleratingChasePattern::reset()
{
    return accelerating_chase_pattern_reset(&native_instance);
}

accelerating_chase_pattern_state_t AcceleratingChasePattern::current_state() const
{
    return accelerating_chase_pattern_get_state(&native_instance);
}

esp_err_t AcceleratingChasePattern::initialization_result() const
{
    return initialization_result_value;
}

accelerating_chase_pattern_t* AcceleratingChasePattern::native_handle()
{
    return &native_instance;
}

const accelerating_chase_pattern_t* AcceleratingChasePattern::native_handle() const
{
    return &native_instance;
}
