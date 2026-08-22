#pragma once

#include <stdbool.h>
#include <stdint.h>

#include <esp_err.h>
#include <esp_adc/adc_oneshot.h>
#include "volk_core/timing/async_delay.h"
#include "volk_core/subscriptions/subscriptions.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct ldr_config_t
{
    async_delay_t* async_delay;
    adc_oneshot_unit_handle_t adc_unit_handle;
    adc_channel_t adc_channel;
    adc_bitwidth_t bitwidth;
    adc_atten_t attenuation;
    uint64_t check_interval_milliseconds;
} ldr_config_t;

typedef struct ldr_t ldr_t;

typedef struct ldr_methods_t
{
    esp_err_t (*start)(ldr_t* ldr, value_subscription_t on_value_changed);
    esp_err_t (*stop)(ldr_t* ldr);
    esp_err_t (*set_bitwidth)(ldr_t* ldr, adc_bitwidth_t bitwidth);
    esp_err_t (*set_attenuation)(ldr_t* ldr, adc_atten_t attenuation);
    bool (*is_running)(const ldr_t* ldr);
    esp_err_t (*get_last_read_result)(const ldr_t* ldr);
} ldr_methods_t;

struct ldr_t
{
    const ldr_methods_t* methods;
    ldr_config_t configuration;
    value_subscription_t on_value_changed;
    subscription_id_t delay_subscription_id;
    esp_err_t last_read_result;
    bool initialized;
};

ldr_config_t ldr_default_configuration(async_delay_t* async_delay, adc_oneshot_unit_handle_t adc_unit_handle, adc_channel_t adc_channel);

esp_err_t ldr_init(ldr_t* ldr, const ldr_config_t* configuration);
esp_err_t ldr_start(ldr_t* ldr, value_subscription_t on_value_changed);
esp_err_t ldr_stop(ldr_t* ldr);
esp_err_t ldr_set_bitwidth(ldr_t* ldr, adc_bitwidth_t bitwidth);
esp_err_t ldr_set_attenuation(ldr_t* ldr, adc_atten_t attenuation);
bool ldr_is_running(const ldr_t* ldr);
esp_err_t ldr_get_last_read_result(const ldr_t* ldr);

#ifdef __cplusplus
}
#endif
