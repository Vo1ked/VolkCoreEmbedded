#pragma once

#include "volk_core/output/blink.h"
#include "volk_core/timing/async_delay.hpp"

#ifdef __cplusplus

struct BlinkOptions
{
public:
    bool active_high = true;
    logger_t* logger = nullptr;
    bool enable_logs = false;
};

class Blink
{
public:
    explicit Blink(AsyncDelay& async_delay_arg, gpio_num_t gpio_number, const BlinkOptions& options = BlinkOptions{});
    ~Blink();

    Blink(const Blink&) = delete;
    Blink& operator=(const Blink&) = delete;
    Blink(Blink&&) = delete;
    Blink& operator=(Blink&&) = delete;

    esp_err_t once(uint64_t on_milliseconds = 100U);
    esp_err_t repeat(uint32_t repeat_count = 3U, uint64_t on_milliseconds = 200U, uint64_t off_milliseconds = 200U);
    esp_err_t loop(uint64_t on_milliseconds = 200U, uint64_t off_milliseconds = 200U);
    esp_err_t stop();
    esp_err_t set_state(blink_state_t state);
    blink_state_t current_state() const;
    bool is_running() const;
    esp_err_t initialization_result() const;

    blink_t* native_handle();
    const blink_t* native_handle() const;

private:
    blink_t native_instance{};
    esp_err_t initialization_result_value = ESP_ERR_INVALID_STATE;
};

#endif
