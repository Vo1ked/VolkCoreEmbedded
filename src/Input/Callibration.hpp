#pragma once

#include <Input/Callibration.h>
#include <Timing/AsyncDelay.hpp>

#ifdef __cplusplus

struct CallibrationOptions
{
public:
    adc_bitwidth_t bitwidth = ADC_BITWIDTH_DEFAULT;
    adc_atten_t attenuation = ADC_ATTEN_DB_12;
    size_t dimensions_count = 10U;
    uint64_t read_delay_milliseconds = 10U;
    message_subscription_t log_subscription{};
    bool enable_logs = false;
};

class Callibration
{
public:
    using Callback = void (*)(int result);

    explicit Callibration(
        AsyncDelay& async_delay,
        adc_oneshot_unit_handle_t adc_unit_handle,
        adc_channel_t adc_channel,
        const CallibrationOptions& options = CallibrationOptions{});

    ~Callibration();

    Callibration(const Callibration&) = delete;
    Callibration& operator=(const Callibration&) = delete;
    Callibration(Callibration&&) = delete;
    Callibration& operator=(Callibration&&) = delete;

    esp_err_t calibrate(Callback on_end = nullptr);
    esp_err_t calibrate(integer_subscription_t on_end);
    esp_err_t stop();
    bool is_running() const;
    int last_result() const;
    esp_err_t initialization_result() const;

    callibration_t* native_handle();
    const callibration_t* native_handle() const;

private:
    static void on_callibration_completed(void* context, int result);

    callibration_t _native_instance{};
    Callback _callback = nullptr;
    esp_err_t _initialization_result = ESP_ERR_INVALID_STATE;
};

#endif
