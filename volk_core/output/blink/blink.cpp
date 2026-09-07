#include "volk_core/output/blink.h"
#include "volk_core/output/blink.hpp"

#include <string.h>

namespace
{
constexpr const char* log_tag = "blink";

void send_log(blink_t* blink, log_message_type_t message_type, const char* message)
{
    if (blink == nullptr || !blink->configuration.enable_logs || blink->configuration.logger == nullptr)
    {
        return;
    }

    switch (message_type)
    {
        case LOG_MESSAGE_TYPE_LOG:
            logger_log(blink->configuration.logger, log_tag, message);
            break;
        case LOG_MESSAGE_TYPE_WARNING:
            logger_warning(blink->configuration.logger, log_tag, message);
            break;
        case LOG_MESSAGE_TYPE_ERROR:
            logger_error(blink->configuration.logger, log_tag, message);
            break;
        default:
            break;
    }
}

esp_err_t schedule_once(blink_t* blink, uint64_t delay_milliseconds, async_delay_callback_t callback, const char* name)
{
    const subscription_t subscription = {blink, callback};
    blink->delay_subscription_id = async_delay_once(blink->configuration.async_delay, delay_milliseconds, subscription, name);

    if (blink->delay_subscription_id == 0U)
    {
        blink_set_state(blink, DISABLED);
        send_log(blink, LOG_MESSAGE_TYPE_ERROR, "Failed to schedule state change");
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}

void finish_once(void* context)
{
    blink_t* blink = static_cast<blink_t*>(context);
    blink->delay_subscription_id = 0U;
    blink_set_state(blink, DISABLED);
}

void finish_loop_state(void* context)
{
    blink_t* blink = static_cast<blink_t*>(context);
    blink->delay_subscription_id = 0U;

    const blink_state_t next_state = blink->current_state == ENABLED ? DISABLED : ENABLED;
    if (blink_set_state(blink, next_state) != ESP_OK)
    {
        return;
    }

    const uint64_t next_delay = next_state == ENABLED ? blink->on_milliseconds : blink->off_milliseconds;
    schedule_once(blink, next_delay, finish_loop_state, next_state == ENABLED ? "Loop Blink On" : "Loop Blink Off");
}

void finish_repeat_state(void* context)
{
    blink_t* blink = static_cast<blink_t*>(context);
    blink->delay_subscription_id = 0U;

    if (blink->current_state == ENABLED)
    {
        if (blink_set_state(blink, DISABLED) != ESP_OK)
        {
            return;
        }

        blink->completed_blink_count++;

        if (blink->completed_blink_count >= blink->target_blink_count)
        {
            send_log(blink, LOG_MESSAGE_TYPE_LOG, "Repeat completed");
            return;
        }

        schedule_once(blink, blink->off_milliseconds, finish_repeat_state, "Repeat Blink Off");
        return;
    }

    if (blink_set_state(blink, ENABLED) != ESP_OK)
    {
        return;
    }

    schedule_once(blink, blink->on_milliseconds, finish_repeat_state, "Repeat Blink On");
}

const blink_methods_t blink_methods = {
    blink_once,
    blink_repeat,
    blink_loop,
    blink_stop,
    blink_set_state,
    blink_get_state,
    blink_is_running
};
}

extern "C" esp_err_t blink_init(blink_t* blink, const blink_config_t* configuration)
{
    if (blink == nullptr || configuration == nullptr || configuration->async_delay == nullptr ||
        !GPIO_IS_VALID_OUTPUT_GPIO(configuration->gpio_number) || configuration->active_level > 1U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(blink, 0, sizeof(*blink));
    blink->methods = &blink_methods;
    blink->configuration = *configuration;
    blink->current_state = DISABLED;

    gpio_config_t gpio_configuration = {
        .pin_bit_mask = 1ULL << static_cast<uint32_t>(configuration->gpio_number),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    const esp_err_t configuration_result = gpio_config(&gpio_configuration);
    if (configuration_result != ESP_OK)
    {
        send_log(blink, LOG_MESSAGE_TYPE_ERROR, "GPIO initialization failed");
        return configuration_result;
    }

    blink->initialized = true;
    const esp_err_t state_result = blink_set_state(blink, DISABLED);
    if (state_result == ESP_OK)
    {
        send_log(blink, LOG_MESSAGE_TYPE_LOG, "Initialized");
    }

    return state_result;
}

extern "C" esp_err_t blink_once(blink_t* blink, uint64_t on_milliseconds)
{
    if (blink == nullptr || !blink->initialized || on_milliseconds == 0U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t stop_result = blink_stop(blink);
    if (stop_result != ESP_OK)
    {
        return stop_result;
    }

    const esp_err_t state_result = blink_set_state(blink, ENABLED);
    if (state_result != ESP_OK)
    {
        return state_result;
    }

    const esp_err_t schedule_result = schedule_once(blink, on_milliseconds, finish_once, "Blink Once");
    if (schedule_result == ESP_OK)
    {
        send_log(blink, LOG_MESSAGE_TYPE_LOG, "One-shot started");
    }

    return schedule_result;
}

extern "C" esp_err_t blink_repeat(blink_t* blink, uint32_t repeat_count, uint64_t on_milliseconds,
                                   uint64_t off_milliseconds)
{
    if (blink == nullptr || !blink->initialized || repeat_count == 0U || on_milliseconds == 0U ||
        off_milliseconds == 0U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t stop_result = blink_stop(blink);
    if (stop_result != ESP_OK)
    {
        return stop_result;
    }

    blink->on_milliseconds = on_milliseconds;
    blink->off_milliseconds = off_milliseconds;
    blink->target_blink_count = repeat_count;
    blink->completed_blink_count = 0U;

    const esp_err_t state_result = blink_set_state(blink, ENABLED);
    if (state_result != ESP_OK)
    {
        return state_result;
    }

    const esp_err_t schedule_result = schedule_once(blink, on_milliseconds, finish_repeat_state, "Repeat Blink On");
    if (schedule_result == ESP_OK)
    {
        send_log(blink, LOG_MESSAGE_TYPE_LOG, "Repeat started");
    }

    return schedule_result;
}

extern "C" esp_err_t blink_loop(blink_t* blink, uint64_t on_milliseconds, uint64_t off_milliseconds)
{
    if (blink == nullptr || !blink->initialized || on_milliseconds == 0U || off_milliseconds == 0U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t stop_result = blink_stop(blink);
    if (stop_result != ESP_OK)
    {
        return stop_result;
    }

    blink->on_milliseconds = on_milliseconds;
    blink->off_milliseconds = off_milliseconds;

    const esp_err_t state_result = blink_set_state(blink, ENABLED);
    if (state_result != ESP_OK)
    {
        return state_result;
    }

    const esp_err_t schedule_result = schedule_once(blink, on_milliseconds, finish_loop_state, "Loop Blink On");
    if (schedule_result == ESP_OK)
    {
        send_log(blink, LOG_MESSAGE_TYPE_LOG, "Loop started");
    }

    return schedule_result;
}

extern "C" esp_err_t blink_stop(blink_t* blink)
{
    if (blink == nullptr || !blink->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const bool was_running = blink->delay_subscription_id != 0U;
    if (was_running)
    {
        if (!async_delay_unsubscribe(blink->configuration.async_delay, blink->delay_subscription_id))
        {
            send_log(blink, LOG_MESSAGE_TYPE_WARNING, "Delay subscription was not found while stopping");
        }

        blink->delay_subscription_id = 0U;
    }

    blink->completed_blink_count = 0U;
    blink->target_blink_count = 0U;
    const esp_err_t state_result = blink_set_state(blink, DISABLED);

    if (was_running && state_result == ESP_OK)
    {
        send_log(blink, LOG_MESSAGE_TYPE_LOG, "Stopped");
    }

    return state_result;
}

extern "C" esp_err_t blink_set_state(blink_t* blink, blink_state_t state)
{
    if (blink == nullptr || !blink->initialized || (state != DISABLED && state != ENABLED))
    {
        return ESP_ERR_INVALID_ARG;
    }

    const uint32_t inactive_level = blink->configuration.active_level == 0U ? 1U : 0U;
    const uint32_t output_level = state == ENABLED ? blink->configuration.active_level : inactive_level;
    const esp_err_t result = gpio_set_level(blink->configuration.gpio_number, output_level);

    if (result == ESP_OK)
    {
        blink->current_state = state;
    }
    else
    {
        send_log(blink, LOG_MESSAGE_TYPE_ERROR, "Failed to update GPIO state");
    }

    return result;
}

extern "C" blink_state_t blink_get_state(const blink_t* blink)
{
    return blink == nullptr ? DISABLED : blink->current_state;
}

extern "C" bool blink_is_running(const blink_t* blink)
{
    return blink != nullptr && blink->delay_subscription_id != 0U;
}

Blink::Blink(AsyncDelay& async_delay_arg, gpio_num_t gpio_number, const BlinkOptions& options)
{
    const blink_config_t configuration = {
        async_delay_arg.native_handle(),
        gpio_number,
        options.active_high ? 1U : 0U,
        options.logger,
        options.enable_logs
    };
    initialization_result_value = blink_init(&native_instance, &configuration);
}

Blink::~Blink()
{
    if (initialization_result_value == ESP_OK)
    {
        blink_stop(&native_instance);
    }
}

esp_err_t Blink::once(uint64_t on_milliseconds)
{
    return blink_once(&native_instance, on_milliseconds);
}

esp_err_t Blink::repeat(uint32_t repeat_count, uint64_t on_milliseconds, uint64_t off_milliseconds)
{
    return blink_repeat(&native_instance, repeat_count, on_milliseconds, off_milliseconds);
}

esp_err_t Blink::loop(uint64_t on_milliseconds, uint64_t off_milliseconds)
{
    return blink_loop(&native_instance, on_milliseconds, off_milliseconds);
}

esp_err_t Blink::stop()
{
    return blink_stop(&native_instance);
}

esp_err_t Blink::set_state(blink_state_t state)
{
    return blink_set_state(&native_instance, state);
}

blink_state_t Blink::current_state() const
{
    return blink_get_state(&native_instance);
}

bool Blink::is_running() const
{
    return blink_is_running(&native_instance);
}

esp_err_t Blink::initialization_result() const
{
    return initialization_result_value;
}

blink_t* Blink::native_handle()
{
    return &native_instance;
}

const blink_t* Blink::native_handle() const
{
    return &native_instance;
}
