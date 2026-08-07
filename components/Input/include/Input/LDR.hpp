#pragma once

#include <Input/LDR.h>
#include <Subscriptions/Subscriptions.hpp>
#include <Timing/AsyncDelay.hpp>

#ifdef __cplusplus

struct LdrOptions
{
public:
    uint64_t check_interval_milliseconds = 10U;
    adc_bitwidth_t bitwidth = ADC_BITWIDTH_DEFAULT;
    adc_atten_t attenuation = ADC_ATTEN_DB_12;
};

class Ldr
{
public:
    explicit Ldr(
        AsyncDelay& async_delay,
        adc_oneshot_unit_handle_t adc_unit_handle,
        adc_channel_t adc_channel,
        const LdrOptions& options = LdrOptions{});

    ~Ldr();

    Ldr(const Ldr&) = delete;
    Ldr& operator=(const Ldr&) = delete;
    Ldr(Ldr&&) = delete;
    Ldr& operator=(Ldr&&) = delete;

    esp_err_t start(ValueSubscription subscription);
    esp_err_t stop();
    esp_err_t set_bitwidth(adc_bitwidth_t bitwidth);
    esp_err_t set_attenuation(adc_atten_t attenuation);
    bool is_running() const;
    esp_err_t last_read_result() const;
    esp_err_t initialization_result() const;

    ldr_t* native_handle();
    const ldr_t* native_handle() const;

private:
    ldr_t _native_instance{};
    esp_err_t _initialization_result = ESP_ERR_INVALID_STATE;
};

#endif
