#pragma once

#include <Output/AcceleratingChasePattern.h>

#ifdef __cplusplus

class AcceleratingChasePattern
{
public:
    explicit AcceleratingChasePattern(const accelerating_chase_pattern_config_t& configuration);
    ~AcceleratingChasePattern();

    AcceleratingChasePattern(const AcceleratingChasePattern&) = delete;
    AcceleratingChasePattern& operator=(const AcceleratingChasePattern&) = delete;
    AcceleratingChasePattern(AcceleratingChasePattern&&) = delete;
    AcceleratingChasePattern& operator=(AcceleratingChasePattern&&) = delete;

    esp_err_t tick();
    esp_err_t reset();
    accelerating_chase_pattern_state_t current_state() const;
    esp_err_t initialization_result() const;

    accelerating_chase_pattern_t* native_handle();
    const accelerating_chase_pattern_t* native_handle() const;

private:
    accelerating_chase_pattern_t native_instance{};
    esp_err_t initialization_result_value = ESP_ERR_INVALID_STATE;
};

#endif
