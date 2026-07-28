#include "volk_core/esp_idf_platform.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <new>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"

namespace
{
    constexpr const char* LogTag = "VolkCore";
    constexpr std::size_t AdcUnitsCount = 2;

    struct EspIdfAnalogInput
    {
    public:
        std::size_t unitIndex;
        adc_channel_t channel;
    };

    struct EspIdfAdcUnit
    {
    public:
        adc_oneshot_unit_handle_t handle = nullptr;
        uint32_t referencesCount = 0;
    };

    struct EspIdfPwmOutput
    {
    public:
        ledc_mode_t speedMode;
        ledc_channel_t channel;
    };

    std::array<EspIdfAdcUnit, AdcUnitsCount> AdcUnits{};
    bool IsGpioInterruptServiceReady = false;

    VolkCoreStatus ConvertError(esp_err_t error)
    {
        switch (error)
        {
            case ESP_OK:
                return VOLK_CORE_STATUS_OK;

            case ESP_ERR_INVALID_ARG:
                return VOLK_CORE_STATUS_INVALID_ARGUMENT;

            case ESP_ERR_NO_MEM:
                return VOLK_CORE_STATUS_OUT_OF_MEMORY;

            case ESP_ERR_NOT_FOUND:
                return VOLK_CORE_STATUS_NOT_FOUND;

            case ESP_ERR_NOT_SUPPORTED:
                return VOLK_CORE_STATUS_NOT_SUPPORTED;

            default:
                return VOLK_CORE_STATUS_PLATFORM_ERROR;
        }
    }

    bool IsValidGpio(uint32_t pin)
    {
        return
            pin < static_cast<uint32_t>(GPIO_NUM_MAX) &&
            GPIO_IS_VALID_GPIO(static_cast<gpio_num_t>(pin));
    }

    bool IsValidOutputGpio(uint32_t pin)
    {
        return
            pin < static_cast<uint32_t>(GPIO_NUM_MAX) &&
            GPIO_IS_VALID_OUTPUT_GPIO(static_cast<gpio_num_t>(pin));
    }

    gpio_pullup_t GetPullUp(VolkCoreDigitalPull pull)
    {
        return pull == VOLK_CORE_DIGITAL_PULL_UP
            ? GPIO_PULLUP_ENABLE
            : GPIO_PULLUP_DISABLE;
    }

    gpio_pulldown_t GetPullDown(VolkCoreDigitalPull pull)
    {
        return pull == VOLK_CORE_DIGITAL_PULL_DOWN
            ? GPIO_PULLDOWN_ENABLE
            : GPIO_PULLDOWN_DISABLE;
    }

    gpio_int_type_t GetInterruptType(
        VolkCoreDigitalInterruptEdge edge
    )
    {
        switch (edge)
        {
            case VOLK_CORE_DIGITAL_INTERRUPT_DISABLED:
                return GPIO_INTR_DISABLE;

            case VOLK_CORE_DIGITAL_INTERRUPT_RISING:
                return GPIO_INTR_POSEDGE;

            case VOLK_CORE_DIGITAL_INTERRUPT_FALLING:
                return GPIO_INTR_NEGEDGE;

            case VOLK_CORE_DIGITAL_INTERRUPT_CHANGE:
                return GPIO_INTR_ANYEDGE;
        }

        return GPIO_INTR_DISABLE;
    }

    adc_atten_t GetAdcAttenuation(
        VolkCoreAnalogAttenuation attenuation
    )
    {
        switch (attenuation)
        {
            case VOLK_CORE_ANALOG_ATTENUATION_0_DB:
                return ADC_ATTEN_DB_0;

            case VOLK_CORE_ANALOG_ATTENUATION_2_5_DB:
                return ADC_ATTEN_DB_2_5;

            case VOLK_CORE_ANALOG_ATTENUATION_6_DB:
                return ADC_ATTEN_DB_6;

            case VOLK_CORE_ANALOG_ATTENUATION_12_DB:
                return ADC_ATTEN_DB_12;
        }

        return ADC_ATTEN_DB_12;
    }

    bool TryGetAdcBitWidth(
        uint8_t bitWidth,
        adc_bitwidth_t& outputBitWidth
    )
    {
        switch (bitWidth)
        {
            case 0:
                outputBitWidth = ADC_BITWIDTH_DEFAULT;
                return true;

            case 9:
                outputBitWidth = ADC_BITWIDTH_9;
                return true;

            case 10:
                outputBitWidth = ADC_BITWIDTH_10;
                return true;

            case 11:
                outputBitWidth = ADC_BITWIDTH_11;
                return true;

            case 12:
                outputBitWidth = ADC_BITWIDTH_12;
                return true;

            case 13:
                outputBitWidth = ADC_BITWIDTH_13;
                return true;

            default:
                return false;
        }
    }

    bool TryGetAdcUnitIndex(
        adc_unit_t unitId,
        std::size_t& outputUnitIndex
    )
    {
        switch (unitId)
        {
            case ADC_UNIT_1:
                outputUnitIndex = 0;
                return true;

            case ADC_UNIT_2:
                outputUnitIndex = 1;
                return true;

            default:
                return false;
        }
    }

    uint64_t GetMilliseconds(void* context)
    {
        static_cast<void>(context);
        return static_cast<uint64_t>(esp_timer_get_time()) /
            UINT64_C(1000);
    }

    void WriteLog(
        void* context,
        VolkCoreLogLevel level,
        const char* message
    )
    {
        static_cast<void>(context);

        if (message == nullptr)
        {
            return;
        }

        switch (level)
        {
            case VOLK_CORE_LOG_LEVEL_ERROR:
                ESP_LOGE(LogTag, "%s", message);
                break;

            case VOLK_CORE_LOG_LEVEL_WARNING:
                ESP_LOGW(LogTag, "%s", message);
                break;

            case VOLK_CORE_LOG_LEVEL_INFO:
                ESP_LOGI(LogTag, "%s", message);
                break;

            case VOLK_CORE_LOG_LEVEL_DEBUG:
                ESP_LOGD(LogTag, "%s", message);
                break;
        }
    }

    VolkCoreStatus ConfigureDigitalOutput(
        void* context,
        uint32_t pin
    )
    {
        static_cast<void>(context);

        if (!IsValidOutputGpio(pin))
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        gpio_config_t configuration{};
        configuration.pin_bit_mask = UINT64_C(1) << pin;
        configuration.mode = GPIO_MODE_OUTPUT;
        configuration.pull_up_en = GPIO_PULLUP_DISABLE;
        configuration.pull_down_en = GPIO_PULLDOWN_DISABLE;
        configuration.intr_type = GPIO_INTR_DISABLE;

        return ConvertError(gpio_config(&configuration));
    }

    VolkCoreStatus WriteDigitalOutput(
        void* context,
        uint32_t pin,
        int32_t level
    )
    {
        static_cast<void>(context);

        if (
            !IsValidOutputGpio(pin) ||
            (level != 0 && level != 1)
        )
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        return ConvertError(
            gpio_set_level(
                static_cast<gpio_num_t>(pin),
                static_cast<uint32_t>(level)
            )
        );
    }

    VolkCoreStatus ConfigureDigitalInput(
        void* context,
        uint32_t pin,
        VolkCoreDigitalPull pull
    )
    {
        static_cast<void>(context);

        if (!IsValidGpio(pin))
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        gpio_config_t configuration{};
        configuration.pin_bit_mask = UINT64_C(1) << pin;
        configuration.mode = GPIO_MODE_INPUT;
        configuration.pull_up_en = GetPullUp(pull);
        configuration.pull_down_en = GetPullDown(pull);
        configuration.intr_type = GPIO_INTR_DISABLE;

        return ConvertError(gpio_config(&configuration));
    }

    VolkCoreStatus ReadDigitalInput(
        void* context,
        uint32_t pin,
        int32_t* outputLevel
    )
    {
        static_cast<void>(context);

        if (!IsValidGpio(pin) || outputLevel == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        *outputLevel = gpio_get_level(
            static_cast<gpio_num_t>(pin)
        );
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus EnsureGpioInterruptService()
    {
        if (IsGpioInterruptServiceReady)
        {
            return VOLK_CORE_STATUS_OK;
        }

        const esp_err_t installError =
            gpio_install_isr_service(0);
        if (
            installError != ESP_OK &&
            installError != ESP_ERR_INVALID_STATE
        )
        {
            return ConvertError(installError);
        }

        IsGpioInterruptServiceReady = true;
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus RegisterDigitalInputInterrupt(
        void* context,
        uint32_t pin,
        VolkCoreDigitalInterruptEdge edge,
        VolkCoreDigitalInterruptCallback callback,
        void* callbackContext
    )
    {
        static_cast<void>(context);

        if (
            !IsValidGpio(pin) ||
            edge == VOLK_CORE_DIGITAL_INTERRUPT_DISABLED ||
            callback == nullptr
        )
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        const VolkCoreStatus serviceStatus =
            EnsureGpioInterruptService();
        if (serviceStatus != VOLK_CORE_STATUS_OK)
        {
            return serviceStatus;
        }

        const gpio_num_t gpioNumber =
            static_cast<gpio_num_t>(pin);
        const esp_err_t interruptTypeError =
            gpio_set_intr_type(
                gpioNumber,
                GetInterruptType(edge)
            );
        if (interruptTypeError != ESP_OK)
        {
            return ConvertError(interruptTypeError);
        }

        return ConvertError(
            gpio_isr_handler_add(
                gpioNumber,
                callback,
                callbackContext
            )
        );
    }

    VolkCoreStatus UnregisterDigitalInputInterrupt(
        void* context,
        uint32_t pin
    )
    {
        static_cast<void>(context);

        if (!IsValidGpio(pin))
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        const gpio_num_t gpioNumber =
            static_cast<gpio_num_t>(pin);
        const esp_err_t removeError =
            gpio_isr_handler_remove(gpioNumber);
        gpio_set_intr_type(gpioNumber, GPIO_INTR_DISABLE);

        return ConvertError(removeError);
    }

    VolkCoreStatus OpenAnalogInput(
        void* context,
        const VolkCoreAnalogInputConfiguration* configuration,
        void** outputAnalogInput
    )
    {
        static_cast<void>(context);

        if (
            configuration == nullptr ||
            outputAnalogInput == nullptr
        )
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        adc_bitwidth_t bitWidth = ADC_BITWIDTH_DEFAULT;
        if (
            !TryGetAdcBitWidth(
                configuration->bit_width,
                bitWidth
            )
        )
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        adc_unit_t unitId = ADC_UNIT_1;
        adc_channel_t channel = ADC_CHANNEL_0;
        const esp_err_t mappingError =
            adc_oneshot_io_to_channel(
                static_cast<int>(configuration->pin),
                &unitId,
                &channel
            );
        if (mappingError != ESP_OK)
        {
            return ConvertError(mappingError);
        }

        std::size_t unitIndex = 0;
        if (!TryGetAdcUnitIndex(unitId, unitIndex))
        {
            return VOLK_CORE_STATUS_NOT_SUPPORTED;
        }

        EspIdfAdcUnit& adcUnit = AdcUnits[unitIndex];
        const bool isNewUnit = adcUnit.handle == nullptr;

        if (isNewUnit)
        {
            adc_oneshot_unit_init_cfg_t unitConfiguration{};
            unitConfiguration.unit_id = unitId;
            unitConfiguration.ulp_mode = ADC_ULP_MODE_DISABLE;

            const esp_err_t createError =
                adc_oneshot_new_unit(
                    &unitConfiguration,
                    &adcUnit.handle
                );
            if (createError != ESP_OK)
            {
                return ConvertError(createError);
            }
        }

        adc_oneshot_chan_cfg_t channelConfiguration{};
        channelConfiguration.bitwidth = bitWidth;
        channelConfiguration.atten = GetAdcAttenuation(
            configuration->attenuation
        );

        const esp_err_t configureError =
            adc_oneshot_config_channel(
                adcUnit.handle,
                channel,
                &channelConfiguration
            );
        if (configureError != ESP_OK)
        {
            if (isNewUnit)
            {
                adc_oneshot_del_unit(adcUnit.handle);
                adcUnit.handle = nullptr;
            }

            return ConvertError(configureError);
        }

        EspIdfAnalogInput* const analogInput =
            new (std::nothrow) EspIdfAnalogInput{
                unitIndex,
                channel
            };
        if (analogInput == nullptr)
        {
            if (isNewUnit)
            {
                adc_oneshot_del_unit(adcUnit.handle);
                adcUnit.handle = nullptr;
            }

            return VOLK_CORE_STATUS_OUT_OF_MEMORY;
        }

        ++adcUnit.referencesCount;
        *outputAnalogInput = analogInput;
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus ReadAnalogInput(
        void* context,
        void* analogInput,
        int32_t* outputRawValue
    )
    {
        static_cast<void>(context);

        if (analogInput == nullptr || outputRawValue == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        const EspIdfAnalogInput* const input =
            static_cast<const EspIdfAnalogInput*>(analogInput);
        if (input->unitIndex >= AdcUnits.size())
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        EspIdfAdcUnit& adcUnit = AdcUnits[input->unitIndex];
        if (adcUnit.handle == nullptr)
        {
            return VOLK_CORE_STATUS_NOT_INITIALIZED;
        }

        int rawValue = 0;
        const esp_err_t readError = adc_oneshot_read(
            adcUnit.handle,
            input->channel,
            &rawValue
        );
        if (readError != ESP_OK)
        {
            return ConvertError(readError);
        }

        *outputRawValue = rawValue;
        return VOLK_CORE_STATUS_OK;
    }

    void CloseAnalogInput(
        void* context,
        void* analogInput
    )
    {
        static_cast<void>(context);

        if (analogInput == nullptr)
        {
            return;
        }

        EspIdfAnalogInput* const input =
            static_cast<EspIdfAnalogInput*>(analogInput);
        if (input->unitIndex < AdcUnits.size())
        {
            EspIdfAdcUnit& adcUnit =
                AdcUnits[input->unitIndex];
            if (adcUnit.referencesCount > 0)
            {
                --adcUnit.referencesCount;
            }

            if (
                adcUnit.referencesCount == 0 &&
                adcUnit.handle != nullptr
            )
            {
                adc_oneshot_del_unit(adcUnit.handle);
                adcUnit.handle = nullptr;
            }
        }

        delete input;
    }

    VolkCoreStatus OpenPwmOutput(
        void* context,
        const VolkCorePwmOutputConfiguration* configuration,
        void** outputPwm
    )
    {
        static_cast<void>(context);

        if (
            configuration == nullptr ||
            outputPwm == nullptr ||
            !IsValidOutputGpio(configuration->pin) ||
            configuration->frequency_hertz == 0 ||
            configuration->channel >=
                static_cast<uint8_t>(LEDC_CHANNEL_MAX) ||
            configuration->timer >=
                static_cast<uint8_t>(LEDC_TIMER_MAX) ||
            configuration->resolution_bits == 0 ||
            configuration->resolution_bits >=
                static_cast<uint8_t>(LEDC_TIMER_BIT_MAX)
        )
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        const ledc_mode_t speedMode = LEDC_LOW_SPEED_MODE;
        const ledc_timer_t timer =
            static_cast<ledc_timer_t>(configuration->timer);
        const ledc_channel_t channel =
            static_cast<ledc_channel_t>(configuration->channel);

        ledc_timer_config_t timerConfiguration{};
        timerConfiguration.speed_mode = speedMode;
        timerConfiguration.duty_resolution =
            static_cast<ledc_timer_bit_t>(
                configuration->resolution_bits
            );
        timerConfiguration.timer_num = timer;
        timerConfiguration.freq_hz =
            configuration->frequency_hertz;
        timerConfiguration.clk_cfg = LEDC_AUTO_CLK;
        timerConfiguration.deconfigure = false;

        const esp_err_t timerError =
            ledc_timer_config(&timerConfiguration);
        if (timerError != ESP_OK)
        {
            return ConvertError(timerError);
        }

        ledc_channel_config_t channelConfiguration{};
        channelConfiguration.gpio_num =
            static_cast<int>(configuration->pin);
        channelConfiguration.speed_mode = speedMode;
        channelConfiguration.channel = channel;
        channelConfiguration.intr_type = LEDC_INTR_DISABLE;
        channelConfiguration.timer_sel = timer;
        channelConfiguration.duty = 0;
        channelConfiguration.hpoint = 0;

        const esp_err_t channelError =
            ledc_channel_config(&channelConfiguration);
        if (channelError != ESP_OK)
        {
            return ConvertError(channelError);
        }

        EspIdfPwmOutput* const pwmOutput =
            new (std::nothrow) EspIdfPwmOutput{
                speedMode,
                channel
            };
        if (pwmOutput == nullptr)
        {
            ledc_stop(speedMode, channel, 0);
            return VOLK_CORE_STATUS_OUT_OF_MEMORY;
        }

        *outputPwm = pwmOutput;
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus WritePwmOutput(
        void* context,
        void* pwmOutput,
        uint32_t duty
    )
    {
        static_cast<void>(context);

        if (pwmOutput == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        const EspIdfPwmOutput* const output =
            static_cast<const EspIdfPwmOutput*>(pwmOutput);
        const esp_err_t setError = ledc_set_duty(
            output->speedMode,
            output->channel,
            duty
        );
        if (setError != ESP_OK)
        {
            return ConvertError(setError);
        }

        return ConvertError(
            ledc_update_duty(
                output->speedMode,
                output->channel
            )
        );
    }

    void ClosePwmOutput(void* context, void* pwmOutput)
    {
        static_cast<void>(context);

        if (pwmOutput == nullptr)
        {
            return;
        }

        EspIdfPwmOutput* const output =
            static_cast<EspIdfPwmOutput*>(pwmOutput);
        ledc_stop(output->speedMode, output->channel, 0);
        delete output;
    }

    VolkCorePlatformApi CreateEspIdfPlatformApi()
    {
        VolkCorePlatformApi platformApi{};
        platformApi.context = nullptr;
        platformApi.get_milliseconds = GetMilliseconds;
        platformApi.write_log = WriteLog;
        platformApi.configure_digital_output =
            ConfigureDigitalOutput;
        platformApi.write_digital_output =
            WriteDigitalOutput;
        platformApi.configure_digital_input =
            ConfigureDigitalInput;
        platformApi.read_digital_input =
            ReadDigitalInput;
        platformApi.register_digital_input_interrupt =
            RegisterDigitalInputInterrupt;
        platformApi.unregister_digital_input_interrupt =
            UnregisterDigitalInputInterrupt;
        platformApi.open_analog_input = OpenAnalogInput;
        platformApi.read_analog_input = ReadAnalogInput;
        platformApi.close_analog_input = CloseAnalogInput;
        platformApi.open_pwm_output = OpenPwmOutput;
        platformApi.write_pwm_output = WritePwmOutput;
        platformApi.close_pwm_output = ClosePwmOutput;
        return platformApi;
    }

    const VolkCorePlatformApi EspIdfPlatformApi =
        CreateEspIdfPlatformApi();
}

extern "C" const VolkCorePlatformApi*
VolkCoreEspIdfPlatform_Get(void)
{
    return &EspIdfPlatformApi;
}

