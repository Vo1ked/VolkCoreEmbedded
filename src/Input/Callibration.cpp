#include <Input/Callibration.h>
#include <Input/Callibration.hpp>

#include <string.h>

namespace
{
void send_log(callibration_t* callibration, const char* message)
{
    if (
        callibration == nullptr ||
        !callibration->configuration.enable_logs ||
        callibration->configuration.log_subscription.callback == nullptr)
    {
        return;
    }

    callibration->configuration.log_subscription.callback(
        callibration->configuration.log_subscription.context,
        message);
}

void on_read_data(void* context);

esp_err_t schedule_next_read(callibration_t* callibration)
{
    const subscription_t subscription = {
        callibration,
        on_read_data
    };

    callibration->delay_subscription_id = async_delay_once(
        callibration->configuration.async_delay,
        callibration->configuration.read_delay_milliseconds,
        subscription,
        "Callibration Read");

    if (callibration->delay_subscription_id == 0U)
    {
        callibration->is_running = false;
        send_log(callibration, "Callibration scheduling failed");
        return ESP_ERR_NO_MEM;
    }

    return ESP_OK;
}

esp_err_t read_data(callibration_t* callibration)
{
    int raw_value = 0;
    const esp_err_t read_result = adc_oneshot_read(
        callibration->configuration.adc_unit_handle,
        callibration->configuration.adc_channel,
        &raw_value);

    if (read_result != ESP_OK)
    {
        callibration->is_running = false;
        send_log(callibration, "Callibration ADC read failed");
        return read_result;
    }

    callibration->current_sum += raw_value;
    callibration->current_read++;

    if (callibration->current_read < callibration->configuration.dimensions_count)
    {
        return schedule_next_read(callibration);
    }

    callibration->last_result = static_cast<int>(
        callibration->current_sum /
        static_cast<int64_t>(callibration->configuration.dimensions_count));
    callibration->is_running = false;
    send_log(callibration, "Callibration completed");

    const integer_subscription_t on_end = callibration->on_end;
    callibration->on_end = {};

    if (on_end.callback != nullptr)
    {
        on_end.callback(on_end.context, callibration->last_result);
    }

    return ESP_OK;
}

void on_read_data(void* context)
{
    callibration_t* callibration = static_cast<callibration_t*>(context);

    if (callibration == nullptr || !callibration->is_running)
    {
        return;
    }

    callibration->delay_subscription_id = 0U;
    read_data(callibration);
}

const callibration_methods_t callibration_methods = {
    callibration_calibrate,
    callibration_stop,
    callibration_is_running,
    callibration_get_last_result
};
}

extern "C" callibration_config_t callibration_default_configuration(
    async_delay_t* async_delay,
    adc_oneshot_unit_handle_t adc_unit_handle,
    adc_channel_t adc_channel)
{
    callibration_config_t configuration = {};
    configuration.async_delay = async_delay;
    configuration.adc_unit_handle = adc_unit_handle;
    configuration.adc_channel = adc_channel;
    configuration.bitwidth = ADC_BITWIDTH_DEFAULT;
    configuration.attenuation = ADC_ATTEN_DB_12;
    configuration.dimensions_count = 10U;
    configuration.read_delay_milliseconds = 10U;
    return configuration;
}

extern "C" esp_err_t callibration_init(
    callibration_t* callibration,
    const callibration_config_t* configuration)
{
    if (
        callibration == nullptr ||
        configuration == nullptr ||
        configuration->async_delay == nullptr ||
        configuration->adc_unit_handle == nullptr ||
        configuration->dimensions_count == 0U)
    {
        return ESP_ERR_INVALID_ARG;
    }

    adc_oneshot_chan_cfg_t channel_configuration = {};
    channel_configuration.bitwidth = configuration->bitwidth;
    channel_configuration.atten = configuration->attenuation;

    const esp_err_t configuration_result = adc_oneshot_config_channel(
        configuration->adc_unit_handle,
        configuration->adc_channel,
        &channel_configuration);

    if (configuration_result != ESP_OK)
    {
        return configuration_result;
    }

    memset(callibration, 0, sizeof(*callibration));
    callibration->methods = &callibration_methods;
    callibration->configuration = *configuration;
    callibration->initialized = true;
    return ESP_OK;
}

extern "C" esp_err_t callibration_calibrate(
    callibration_t* callibration,
    integer_subscription_t on_end)
{
    if (callibration == nullptr || !callibration->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    const esp_err_t stop_result = callibration_stop(callibration);
    if (stop_result != ESP_OK)
    {
        return stop_result;
    }

    callibration->on_end = on_end;
    callibration->current_read = 0U;
    callibration->current_sum = 0;
    callibration->is_running = true;
    return read_data(callibration);
}

extern "C" esp_err_t callibration_stop(callibration_t* callibration)
{
    if (callibration == nullptr || !callibration->initialized)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (callibration->delay_subscription_id != 0U)
    {
        async_delay_unsubscribe(
            callibration->configuration.async_delay,
            callibration->delay_subscription_id);
        callibration->delay_subscription_id = 0U;
    }

    callibration->on_end = {};
    callibration->is_running = false;
    return ESP_OK;
}

extern "C" bool callibration_is_running(const callibration_t* callibration)
{
    return callibration != nullptr &&
        callibration->initialized &&
        callibration->is_running;
}

extern "C" int callibration_get_last_result(const callibration_t* callibration)
{
    return callibration == nullptr ? 0 : callibration->last_result;
}

Callibration::Callibration(
    AsyncDelay& async_delay,
    adc_oneshot_unit_handle_t adc_unit_handle,
    adc_channel_t adc_channel,
    const CallibrationOptions& options)
{
    callibration_config_t configuration = callibration_default_configuration(
        async_delay.native_handle(),
        adc_unit_handle,
        adc_channel);
    configuration.bitwidth = options.bitwidth;
    configuration.attenuation = options.attenuation;
    configuration.dimensions_count = options.dimensions_count;
    configuration.read_delay_milliseconds = options.read_delay_milliseconds;
    configuration.log_subscription = options.log_subscription;
    configuration.enable_logs = options.enable_logs;

    _initialization_result = callibration_init(&_native_instance, &configuration);
}

Callibration::~Callibration()
{
    if (_initialization_result == ESP_OK)
    {
        callibration_stop(&_native_instance);
    }
}

esp_err_t Callibration::calibrate(Callback on_end)
{
    _callback = on_end;
    const integer_subscription_t subscription = on_end == nullptr
        ? integer_subscription_t{}
        : integer_subscription_t{this, on_callibration_completed};
    return callibration_calibrate(&_native_instance, subscription);
}

esp_err_t Callibration::calibrate(integer_subscription_t on_end)
{
    _callback = nullptr;
    return callibration_calibrate(&_native_instance, on_end);
}

esp_err_t Callibration::stop()
{
    _callback = nullptr;
    return callibration_stop(&_native_instance);
}

bool Callibration::is_running() const
{
    return callibration_is_running(&_native_instance);
}

int Callibration::last_result() const
{
    return callibration_get_last_result(&_native_instance);
}

esp_err_t Callibration::initialization_result() const
{
    return _initialization_result;
}

callibration_t* Callibration::native_handle()
{
    return &_native_instance;
}

const callibration_t* Callibration::native_handle() const
{
    return &_native_instance;
}

void Callibration::on_callibration_completed(void* context, int result)
{
    Callibration* callibration = static_cast<Callibration*>(context);

    if (callibration != nullptr && callibration->_callback != nullptr)
    {
        const Callback callback = callibration->_callback;
        callibration->_callback = nullptr;
        callback(result);
    }
}
