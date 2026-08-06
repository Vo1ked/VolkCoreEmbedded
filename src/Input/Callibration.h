#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <esp_adc/adc_oneshot.h>
#include <esp_err.h>
#include <Subscriptions/Subscriptions.h>
#include <Timing/AsyncDelay.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct callibration_config_t
{
    async_delay_t* async_delay;
    adc_oneshot_unit_handle_t adc_unit_handle;
    adc_channel_t adc_channel;
    adc_bitwidth_t bitwidth;
    adc_atten_t attenuation;
    size_t dimensions_count;
    uint64_t read_delay_milliseconds;
    message_subscription_t log_subscription;
    bool enable_logs;
} callibration_config_t;

typedef struct callibration_t callibration_t;

typedef struct callibration_methods_t
{
    esp_err_t (*calibrate)(
        callibration_t* callibration,
        integer_subscription_t on_end);

    esp_err_t (*stop)(callibration_t* callibration);
    bool (*is_running)(const callibration_t* callibration);
    int (*get_last_result)(const callibration_t* callibration);
} callibration_methods_t;

struct callibration_t
{
    const callibration_methods_t* methods;
    callibration_config_t configuration;
    integer_subscription_t on_end;
    subscription_id_t delay_subscription_id;
    size_t current_read;
    int64_t current_sum;
    int last_result;
    bool initialized;
    bool is_running;
};

callibration_config_t callibration_default_configuration(
    async_delay_t* async_delay,
    adc_oneshot_unit_handle_t adc_unit_handle,
    adc_channel_t adc_channel);

esp_err_t callibration_init(
    callibration_t* callibration,
    const callibration_config_t* configuration);

esp_err_t callibration_calibrate(
    callibration_t* callibration,
    integer_subscription_t on_end);

esp_err_t callibration_stop(callibration_t* callibration);
bool callibration_is_running(const callibration_t* callibration);
int callibration_get_last_result(const callibration_t* callibration);

#ifdef __cplusplus
}
#endif
