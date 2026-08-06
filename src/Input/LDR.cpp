#include <Input/LDR.h>
#include <Input/LDR.hpp>

#include <string.h>

namespace
{
esp_err_t configure_channel(
    ldr_t* ldr,
    adc_bitwidth_t bitwidth,
    adc_atten_t attenuation)
{
    adc_oneshot_chan_cfg_t channel_configuration = {};
    channel_configuration.bitwidth = bitwidth;
    channel_configuration.atten = attenuation;

    return adc_oneshot_config_channel(
        ldr->configuration.adc_unit_handle,
        ldr->configuration.adc_channel,
        &channel_configuration);
}

void on_value_changed(void* context)
{
    ldr_t* ldr = static_cast<ldr_t*>(context);

    if (ldr == nullptr || ldr->on_value_changed.callback == nullptr)
    {
        return;
    }

    int raw_value = 0;
    ldr->last_read_result = adc_oneshot_read(
        ldr->configuration.adc_unit_handle,
        ldr->configuration.adc_channel,
        &raw_value);

    if (ldr->last_read_result == ESP_OK)
    {
        ldr->on_value_changed.callback(
            ldr->on_value_changed.context,
            static_cast<float>(raw_value));
    }
}

const ldr_methods_t ldr_methods = {
    ldr_start,
    ldr_stop,
    ldr_set_bitwidth,
    ldr_set_attenuation,
    ldr_is_running,
    ldr_get_last_read_result
};
}

extern "C" ldr_config_t ldr_default_configuration(
    async_delay_t* async_delay,
    adc_oneshot_unit_handle_t adc_unit_handle,
    adc_channel_t adc_channel)
{
    ldr_config_t configuration = {};
    configuration.async_delay = async_delay;
    configuration.adc_unit_handle = adc_unit_handle;
    configuration.adc_channel = adc_channel;
    configuration.bitwidth = ADC_BITWIDTH_DEFAULT;
    configuration.attenuation = ADC_ATTEN_DB_12;
    configuration.check_interval_milliseconds = 10U;
    return configuration;
}

extern "C" esp_err_t ldr_init(
    ldr_t* ldr,
    const ldr_config_t* configuration)
{
    if (
        ldr == nullptr ||
        configuration == nullptr ||
        configuration->async_delay == nullptr ||
        configuration->adc_unit_handle == nullptr ||
        configuration->check_interval_milliseconds == 0U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    memset(ldr, 0, sizeof(*ldr));
    ldr->methods = &ldr_methods;
    ldr->configuration = *configuration;
    ldr->last_read_result = ESP_OK;

    const esp_err_t configuration_result = configure_channel(
        ldr,
        configuration->bitwidth,
        configuration->attenuation);

    if (configuration_result != ESP_OK)
    {
        return configuration_result;
    }

    ldr->initialized = true;
    return ESP_OK;
}

extern "C" esp_err_t ldr_start(
    ldr_t* ldr,
    value_subscription_t on_value_changed_subscription)
{
    if (
        ldr == nullptr ||
        !ldr->initialized ||
        on_value_changed_subscription.callback == nullptr)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t stop_result = ldr_stop(ldr);
    if (stop_result != ESP_OK)
    {
        return stop_result;
    }

    ldr->on_value_changed = on_value_changed_subscription;
    const subscription_t subscription = {
        ldr,
        on_value_changed
    };

    ldr->delay_subscription_id = async_delay_every(
        ldr->configuration.async_delay,
        ldr->configuration.check_interval_milliseconds,
        subscription,
        "LDR Value Read");

    return ldr->delay_subscription_id == 0U ? ESP_ERR_NO_MEM : ESP_OK;
}

extern "C" esp_err_t ldr_stop(ldr_t* ldr)
{
    if (ldr == nullptr || !ldr->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (ldr->delay_subscription_id != 0U)
    {
        async_delay_unsubscribe(
            ldr->configuration.async_delay,
            ldr->delay_subscription_id);
        ldr->delay_subscription_id = 0U;
    }

    ldr->on_value_changed = {};
    return ESP_OK;
}

extern "C" esp_err_t ldr_set_bitwidth(
    ldr_t* ldr,
    adc_bitwidth_t bitwidth)
{
    if (ldr == nullptr || !ldr->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t result = configure_channel(
        ldr,
        bitwidth,
        ldr->configuration.attenuation);

    if (result == ESP_OK)
    {
        ldr->configuration.bitwidth = bitwidth;
    }

    return result;
}

extern "C" esp_err_t ldr_set_attenuation(
    ldr_t* ldr,
    adc_atten_t attenuation)
{
    if (ldr == nullptr || !ldr->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t result = configure_channel(
        ldr,
        ldr->configuration.bitwidth,
        attenuation);

    if (result == ESP_OK)
    {
        ldr->configuration.attenuation = attenuation;
    }

    return result;
}

extern "C" bool ldr_is_running(const ldr_t* ldr)
{
    return ldr != nullptr &&
        ldr->initialized &&
        ldr->delay_subscription_id != 0U;
}

extern "C" esp_err_t ldr_get_last_read_result(const ldr_t* ldr)
{
    return ldr == nullptr ? ESP_ERR_INVALID_ARG : ldr->last_read_result;
}

Ldr::Ldr(
    AsyncDelay& async_delay,
    adc_oneshot_unit_handle_t adc_unit_handle,
    adc_channel_t adc_channel,
    const LdrOptions& options)
{
    ldr_config_t configuration = ldr_default_configuration(
        async_delay.native_handle(),
        adc_unit_handle,
        adc_channel);
    configuration.check_interval_milliseconds = options.check_interval_milliseconds;
    configuration.bitwidth = options.bitwidth;
    configuration.attenuation = options.attenuation;
    _initialization_result = ldr_init(&_native_instance, &configuration);
}

Ldr::~Ldr()
{
    if (_initialization_result == ESP_OK)
    {
        ldr_stop(&_native_instance);
    }
}

esp_err_t Ldr::start(ValueSubscription subscription)
{
    return ldr_start(&_native_instance, subscription);
}

esp_err_t Ldr::stop()
{
    return ldr_stop(&_native_instance);
}

esp_err_t Ldr::set_bitwidth(adc_bitwidth_t bitwidth)
{
    return ldr_set_bitwidth(&_native_instance, bitwidth);
}

esp_err_t Ldr::set_attenuation(adc_atten_t attenuation)
{
    return ldr_set_attenuation(&_native_instance, attenuation);
}

bool Ldr::is_running() const
{
    return ldr_is_running(&_native_instance);
}

esp_err_t Ldr::last_read_result() const
{
    return ldr_get_last_read_result(&_native_instance);
}

esp_err_t Ldr::initialization_result() const
{
    return _initialization_result;
}

ldr_t* Ldr::native_handle()
{
    return &_native_instance;
}

const ldr_t* Ldr::native_handle() const
{
    return &_native_instance;
}
