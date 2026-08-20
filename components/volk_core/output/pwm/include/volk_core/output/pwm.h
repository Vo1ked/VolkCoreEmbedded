#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <driver/gpio.h>
#include <driver/ledc.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct pwm_config_t
{
    gpio_num_t gpio_number;
    ledc_mode_t speed_mode;
    ledc_timer_t timer;
    ledc_channel_t channel;
    uint32_t frequency_hertz;
    ledc_timer_bit_t duty_resolution;
    ledc_clk_cfg_t clock_source;
    bool output_invert;
} pwm_config_t;

typedef struct pwm_t pwm_t;

typedef struct pwm_methods_t
{
    esp_err_t (*set_level)(pwm_t* pwm, uint32_t level);
    esp_err_t (*stop)(pwm_t* pwm, uint32_t idle_level);
    uint32_t (*get_level)(const pwm_t* pwm);
    uint32_t (*get_maximum_level)(const pwm_t* pwm);
} pwm_methods_t;

struct pwm_t
{
    const pwm_methods_t* methods;
    pwm_config_t configuration;
    uint32_t current_level;
    uint32_t maximum_level;
    bool initialized;
};

pwm_config_t pwm_default_configuration(gpio_num_t gpio_number);
esp_err_t pwm_init(pwm_t* pwm, const pwm_config_t* configuration);
esp_err_t pwm_set_level(pwm_t* pwm, uint32_t level);
esp_err_t pwm_stop(pwm_t* pwm, uint32_t idle_level);
uint32_t pwm_get_level(const pwm_t* pwm);
uint32_t pwm_get_maximum_level(const pwm_t* pwm);

#ifdef __cplusplus
}
#endif
