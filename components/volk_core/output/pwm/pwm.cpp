#include "volk_core/output/pwm.h"
#include "volk_core/output/pwm.hpp"

#include <string.h>

namespace
{
const pwm_methods_t pwm_methods = {
    pwm_set_level,
    pwm_stop,
    pwm_get_level,
    pwm_get_maximum_level
};

bool calculate_maximum_level(ledc_timer_bit_t duty_resolution, uint32_t* maximum_level)
{
    const uint32_t resolution_bits = static_cast<uint32_t>(duty_resolution);
    if (maximum_level == nullptr || resolution_bits == 0U || resolution_bits >= 32U)
    {
        return false;
    }

    *maximum_level = static_cast<uint32_t>((1ULL << resolution_bits) - 1ULL);
    return true;
}
}

extern "C" pwm_config_t pwm_default_configuration(gpio_num_t gpio_number)
{
    pwm_config_t configuration = {};
    configuration.gpio_number = gpio_number;
    configuration.speed_mode = LEDC_LOW_SPEED_MODE;
    configuration.timer = LEDC_TIMER_0;
    configuration.channel = LEDC_CHANNEL_0;
    configuration.frequency_hertz = 1000U;
    configuration.duty_resolution = LEDC_TIMER_8_BIT;
    configuration.clock_source = LEDC_AUTO_CLK;
    configuration.output_invert = false;
    return configuration;
}

extern "C" esp_err_t pwm_init(pwm_t* pwm, const pwm_config_t* configuration)
{
    uint32_t maximum_level = 0U;
    if (pwm == nullptr || configuration == nullptr || !GPIO_IS_VALID_OUTPUT_GPIO(configuration->gpio_number) ||
        configuration->frequency_hertz == 0U ||
        !calculate_maximum_level(configuration->duty_resolution, &maximum_level))
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(pwm, 0, sizeof(*pwm));
    pwm->methods = &pwm_methods;
    pwm->configuration = *configuration;
    pwm->maximum_level = maximum_level;

    ledc_timer_config_t timer_configuration = {};
    timer_configuration.speed_mode = configuration->speed_mode;
    timer_configuration.duty_resolution = configuration->duty_resolution;
    timer_configuration.timer_num = configuration->timer;
    timer_configuration.freq_hz = configuration->frequency_hertz;
    timer_configuration.clk_cfg = configuration->clock_source;

    const esp_err_t timer_result = ledc_timer_config(&timer_configuration);
    if (timer_result != ESP_OK)
    {
        return timer_result;
    }

    ledc_channel_config_t channel_configuration = {};
    channel_configuration.gpio_num = static_cast<int>(configuration->gpio_number);
    channel_configuration.speed_mode = configuration->speed_mode;
    channel_configuration.channel = configuration->channel;
    channel_configuration.intr_type = LEDC_INTR_DISABLE;
    channel_configuration.timer_sel = configuration->timer;
    channel_configuration.duty = 0U;
    channel_configuration.hpoint = 0U;
    channel_configuration.flags.output_invert = configuration->output_invert ? 1U : 0U;

    const esp_err_t channel_result = ledc_channel_config(&channel_configuration);
    if (channel_result != ESP_OK)
    {
        return channel_result;
    }

    pwm->initialized = true;
    return ESP_OK;
}

extern "C" esp_err_t pwm_set_level(pwm_t* pwm, uint32_t level)
{
    if (pwm == nullptr || !pwm->initialized || level > pwm->maximum_level)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t result = ledc_set_duty_and_update(
        pwm->configuration.speed_mode,
        pwm->configuration.channel,
        level,
        0U);

    if (result == ESP_OK)
    {
        pwm->current_level = level;
    }

    return result;
}

extern "C" esp_err_t pwm_stop(pwm_t* pwm, uint32_t idle_level)
{
    if (pwm == nullptr || !pwm->initialized || idle_level > 1U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t result = ledc_stop(pwm->configuration.speed_mode, pwm->configuration.channel, idle_level);
    if (result == ESP_OK)
    {
        pwm->current_level = 0U;
    }

    return result;
}

extern "C" uint32_t pwm_get_level(const pwm_t* pwm)
{
    return pwm == nullptr ? 0U : pwm->current_level;
}

extern "C" uint32_t pwm_get_maximum_level(const pwm_t* pwm)
{
    return pwm == nullptr ? 0U : pwm->maximum_level;
}

Pwm::Pwm(gpio_num_t gpio_number)
    : Pwm(pwm_default_configuration(gpio_number)){ }

Pwm::Pwm(const pwm_config_t& configuration)
{
    initialization_result_value = pwm_init(&native_instance, &configuration);
}

Pwm::~Pwm()
{
    if (initialization_result_value == ESP_OK)
    {
        pwm_stop(&native_instance, 0U);
    }
}

esp_err_t Pwm::set_level(uint32_t level)
{
    return pwm_set_level(&native_instance, level);
}

esp_err_t Pwm::stop(uint32_t idle_level)
{
    return pwm_stop(&native_instance, idle_level);
}

uint32_t Pwm::current_level() const
{
    return pwm_get_level(&native_instance);
}

uint32_t Pwm::maximum_level() const
{
    return pwm_get_maximum_level(&native_instance);
}

esp_err_t Pwm::initialization_result() const
{
    return initialization_result_value;
}

pwm_t* Pwm::native_handle()
{
    return &native_instance;
}

const pwm_t* Pwm::native_handle() const
{
    return &native_instance;
}
