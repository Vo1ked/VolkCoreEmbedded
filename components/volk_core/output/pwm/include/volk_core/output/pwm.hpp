#pragma once

#include "volk_core/output/pwm.h"

#ifdef __cplusplus

class Pwm
{
public:
    explicit Pwm(gpio_num_t gpio_number);
    explicit Pwm(const pwm_config_t& configuration);
    ~Pwm();

    Pwm(const Pwm&) = delete;
    Pwm& operator=(const Pwm&) = delete;
    Pwm(Pwm&&) = delete;
    Pwm& operator=(Pwm&&) = delete;

    esp_err_t set_level(uint32_t level);
    esp_err_t stop(uint32_t idle_level = 0U);
    uint32_t current_level() const;
    uint32_t maximum_level() const;
    esp_err_t initialization_result() const;

    pwm_t* native_handle();
    const pwm_t* native_handle() const;

private:
    pwm_t native_instance{};
    esp_err_t initialization_result_value = ESP_ERR_INVALID_STATE;
};

#endif
