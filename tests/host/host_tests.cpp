#include <cassert>
#include <cstdint>

#include "volk_core/volk_core.h"

namespace
{
    struct MockAnalogInput
    {
    public:
        int32_t rawValue;
    };

    struct MockPwmOutput
    {
    public:
        uint32_t duty;
    };

    struct MockPlatform
    {
    public:
        uint64_t milliseconds = 0;
        int32_t digitalLevels[64]{};
        VolkCoreDigitalInterruptCallback interruptCallbacks[64]{};
        void* interruptContexts[64]{};
        int32_t analogValue = 0;
    };

    uint64_t GetMilliseconds(void* context)
    {
        return static_cast<MockPlatform*>(context)->milliseconds;
    }

    VolkCoreStatus ConfigureDigitalOutput(
        void* context,
        uint32_t pin
    )
    {
        static_cast<void>(context);
        return pin < 64
            ? VOLK_CORE_STATUS_OK
            : VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    VolkCoreStatus WriteDigitalOutput(
        void* context,
        uint32_t pin,
        int32_t level
    )
    {
        if (pin >= 64)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        static_cast<MockPlatform*>(context)->
            digitalLevels[pin] = level;
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus ConfigureDigitalInput(
        void* context,
        uint32_t pin,
        VolkCoreDigitalPull pull
    )
    {
        static_cast<void>(context);
        static_cast<void>(pull);
        return pin < 64
            ? VOLK_CORE_STATUS_OK
            : VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    VolkCoreStatus ReadDigitalInput(
        void* context,
        uint32_t pin,
        int32_t* outputLevel
    )
    {
        if (pin >= 64 || outputLevel == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        *outputLevel = static_cast<MockPlatform*>(context)->
            digitalLevels[pin];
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
        static_cast<void>(edge);
        if (pin >= 64 || callback == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        MockPlatform* const platform =
            static_cast<MockPlatform*>(context);
        platform->interruptCallbacks[pin] = callback;
        platform->interruptContexts[pin] = callbackContext;
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus UnregisterDigitalInputInterrupt(
        void* context,
        uint32_t pin
    )
    {
        if (pin >= 64)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        MockPlatform* const platform =
            static_cast<MockPlatform*>(context);
        platform->interruptCallbacks[pin] = nullptr;
        platform->interruptContexts[pin] = nullptr;
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus OpenAnalogInput(
        void* context,
        const VolkCoreAnalogInputConfiguration* configuration,
        void** outputAnalogInput
    )
    {
        if (configuration == nullptr || outputAnalogInput == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        MockAnalogInput* const analogInput =
            new MockAnalogInput{
                static_cast<MockPlatform*>(context)->analogValue
            };
        *outputAnalogInput = analogInput;
        return VOLK_CORE_STATUS_OK;
    }

    VolkCoreStatus ReadAnalogInput(
        void* context,
        void* analogInput,
        int32_t* outputRawValue
    )
    {
        if (analogInput == nullptr || outputRawValue == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        MockAnalogInput* const input =
            static_cast<MockAnalogInput*>(analogInput);
        input->rawValue =
            static_cast<MockPlatform*>(context)->analogValue;
        *outputRawValue = input->rawValue;
        return VOLK_CORE_STATUS_OK;
    }

    void CloseAnalogInput(void* context, void* analogInput)
    {
        static_cast<void>(context);
        delete static_cast<MockAnalogInput*>(analogInput);
    }

    VolkCoreStatus OpenPwmOutput(
        void* context,
        const VolkCorePwmOutputConfiguration* configuration,
        void** outputPwm
    )
    {
        static_cast<void>(context);
        if (configuration == nullptr || outputPwm == nullptr)
        {
            return VOLK_CORE_STATUS_INVALID_ARGUMENT;
        }

        *outputPwm = new MockPwmOutput{0};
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

        static_cast<MockPwmOutput*>(pwmOutput)->duty = duty;
        return VOLK_CORE_STATUS_OK;
    }

    void ClosePwmOutput(void* context, void* pwmOutput)
    {
        static_cast<void>(context);
        delete static_cast<MockPwmOutput*>(pwmOutput);
    }

    VolkCorePlatformApi CreatePlatformApi(MockPlatform& platform)
    {
        VolkCorePlatformApi platformApi{};
        platformApi.context = &platform;
        platformApi.get_milliseconds = GetMilliseconds;
        platformApi.configure_digital_output =
            ConfigureDigitalOutput;
        platformApi.write_digital_output = WriteDigitalOutput;
        platformApi.configure_digital_input = ConfigureDigitalInput;
        platformApi.read_digital_input = ReadDigitalInput;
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

    void IncrementCounter(void* context)
    {
        ++*static_cast<uint32_t*>(context);
    }

    void RecordButtonEvent(
        void* context,
        VolkCoreButtonEvent event
    )
    {
        uint32_t* const eventCounts =
            static_cast<uint32_t*>(context);
        ++eventCounts[static_cast<uint32_t>(event)];
    }

    void RecordValue(void* context, float value)
    {
        *static_cast<float*>(context) = value;
    }

    void RecordInteger(void* context, int32_t value)
    {
        *static_cast<int32_t*>(context) = value;
    }

    void CountStateEnter(
        void* context,
        VolkCoreButton* button
    )
    {
        assert(button != nullptr);
        ++*static_cast<uint32_t*>(context);
    }

    void TriggerPinInterrupt(MockPlatform& platform, uint32_t pin)
    {
        assert(platform.interruptCallbacks[pin] != nullptr);
        platform.interruptCallbacks[pin](
            platform.interruptContexts[pin]
        );
    }

    void TestAsyncDelay(
        MockPlatform& platform,
        const VolkCorePlatformApi& platformApi
    )
    {
        VolkCoreAsyncDelay* asyncDelay = nullptr;
        assert(
            VolkCoreAsyncDelay_Create(
                &platformApi,
                false,
                &asyncDelay
            ) == VOLK_CORE_STATUS_OK
        );

        uint32_t callbackCount = 0;
        assert(
            VolkCoreAsyncDelay_ScheduleOnce(
                asyncDelay,
                10,
                {&callbackCount, IncrementCounter},
                "Host once"
            ) != 0
        );

        platform.milliseconds = 9;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        assert(callbackCount == 0);

        platform.milliseconds = 10;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        assert(callbackCount == 1);

        platform.milliseconds = 0;
        const uint32_t repeatedSubscriptionId =
            VolkCoreAsyncDelay_ScheduleEvery(
                asyncDelay,
                5,
                {&callbackCount, IncrementCounter},
                "Host every"
            );
        assert(repeatedSubscriptionId != 0);

        platform.milliseconds = 5;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        platform.milliseconds = 10;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        assert(callbackCount == 3);
        assert(
            VolkCoreAsyncDelay_Unsubscribe(
                asyncDelay,
                repeatedSubscriptionId
            )
        );

        VolkCoreAsyncDelay_Destroy(asyncDelay);
    }

    void TestBlink(
        MockPlatform& platform,
        const VolkCorePlatformApi& platformApi
    )
    {
        platform.milliseconds = 0;
        VolkCoreAsyncDelay* asyncDelay = nullptr;
        assert(
            VolkCoreAsyncDelay_Create(
                &platformApi,
                false,
                &asyncDelay
            ) == VOLK_CORE_STATUS_OK
        );

        VolkCoreBlink* blink = nullptr;
        assert(
            VolkCoreBlink_Create(
                asyncDelay,
                2,
                true,
                &blink
            ) == VOLK_CORE_STATUS_OK
        );
        assert(platform.digitalLevels[2] == 0);

        assert(VolkCoreBlink_Once(blink, 100) != 0);
        assert(platform.digitalLevels[2] == 1);

        platform.milliseconds = 100;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        assert(platform.digitalLevels[2] == 0);

        VolkCoreBlink_Destroy(blink);
        VolkCoreAsyncDelay_Destroy(asyncDelay);
    }

    void TestButton(
        MockPlatform& platform,
        const VolkCorePlatformApi& platformApi
    )
    {
        constexpr uint32_t ButtonPin = 0;
        platform.milliseconds = 0;
        platform.digitalLevels[ButtonPin] = 1;

        uint32_t eventCounts[4]{};
        VolkCoreButtonConfiguration configuration{};
        configuration.pin = ButtonPin;
        configuration.pull = VOLK_CORE_DIGITAL_PULL_UP;
        configuration.pressed_level = 0;
        configuration.debounce_milliseconds = 20;
        configuration.long_press_milliseconds = 100;
        configuration.enable_long_press = true;

        VolkCoreButton* button = nullptr;
        assert(
            VolkCoreButton_Create(
                &platformApi,
                &configuration,
                {eventCounts, RecordButtonEvent},
                &button
            ) == VOLK_CORE_STATUS_OK
        );

        uint32_t stateEnterCounts[2]{};
        const VolkCoreButtonStateDefinition stateDefinitions[] =
        {
            {
                0,
                &stateEnterCounts[0],
                CountStateEnter,
                nullptr,
                nullptr
            },
            {
                1,
                &stateEnterCounts[1],
                CountStateEnter,
                nullptr,
                nullptr
            }
        };
        const VolkCoreButtonStateTransition transitions[] =
        {
            {
                0,
                VOLK_CORE_BUTTON_EVENT_PRESSED,
                1
            },
            {
                1,
                VOLK_CORE_BUTTON_EVENT_RELEASED,
                0
            }
        };
        const VolkCoreButtonStateGraphConfiguration graphConfiguration =
        {
            stateDefinitions,
            2,
            transitions,
            2,
            0
        };
        assert(
            VolkCoreButton_ConfigureStateGraph(
                button,
                &graphConfiguration
            ) == VOLK_CORE_STATUS_OK
        );
        assert(
            VolkCoreButton_Start(button) ==
            VOLK_CORE_STATUS_OK
        );
        assert(
            VolkCoreButton_GetCurrentStateId(button) == 0
        );
        assert(stateEnterCounts[0] == 1);

        platform.digitalLevels[ButtonPin] = 0;
        TriggerPinInterrupt(platform, ButtonPin);
        VolkCoreButton_Tick(button);

        platform.milliseconds = 20;
        VolkCoreButton_Tick(button);
        assert(
            eventCounts[VOLK_CORE_BUTTON_EVENT_PRESSED] == 1
        );
        assert(
            VolkCoreButton_GetCurrentStateId(button) == 1
        );
        assert(stateEnterCounts[1] == 1);

        platform.milliseconds = 120;
        VolkCoreButton_Tick(button);
        assert(
            eventCounts[VOLK_CORE_BUTTON_EVENT_LONG_PRESS] == 1
        );

        platform.digitalLevels[ButtonPin] = 1;
        TriggerPinInterrupt(platform, ButtonPin);
        VolkCoreButton_Tick(button);
        platform.milliseconds = 140;
        VolkCoreButton_Tick(button);

        assert(
            eventCounts[VOLK_CORE_BUTTON_EVENT_RELEASED] == 1
        );
        assert(
            eventCounts[VOLK_CORE_BUTTON_EVENT_SHORT_PRESS] == 0
        );
        assert(
            VolkCoreButton_GetCurrentStateId(button) == 0
        );
        assert(stateEnterCounts[0] == 2);

        VolkCoreButton_Destroy(button);
    }

    void TestLdrAndCalibration(
        MockPlatform& platform,
        const VolkCorePlatformApi& platformApi
    )
    {
        platform.milliseconds = 0;
        platform.analogValue = 123;

        VolkCoreAsyncDelay* asyncDelay = nullptr;
        assert(
            VolkCoreAsyncDelay_Create(
                &platformApi,
                false,
                &asyncDelay
            ) == VOLK_CORE_STATUS_OK
        );

        VolkCoreLdrConfiguration ldrConfiguration{};
        ldrConfiguration.analog_input.pin = 1;
        ldrConfiguration.analog_input.bit_width = 12;
        ldrConfiguration.analog_input.attenuation =
            VOLK_CORE_ANALOG_ATTENUATION_12_DB;
        ldrConfiguration.check_interval_milliseconds = 10;

        VolkCoreLdr* ldr = nullptr;
        assert(
            VolkCoreLdr_Create(
                asyncDelay,
                &ldrConfiguration,
                &ldr
            ) == VOLK_CORE_STATUS_OK
        );

        float ldrValue = -1.0F;
        assert(
            VolkCoreLdr_Start(
                ldr,
                {&ldrValue, RecordValue}
            ) == VOLK_CORE_STATUS_OK
        );

        platform.milliseconds = 10;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        assert(ldrValue == 123.0F);
        VolkCoreLdr_Destroy(ldr);

        VolkCoreCalibrationConfiguration calibrationConfiguration{};
        calibrationConfiguration.analog_input.pin = 1;
        calibrationConfiguration.analog_input.bit_width = 12;
        calibrationConfiguration.analog_input.attenuation =
            VOLK_CORE_ANALOG_ATTENUATION_12_DB;
        calibrationConfiguration.measurements_count = 3;
        calibrationConfiguration.read_interval_milliseconds = 5;

        VolkCoreCalibration* calibration = nullptr;
        assert(
            VolkCoreCalibration_Create(
                asyncDelay,
                &calibrationConfiguration,
                &calibration
            ) == VOLK_CORE_STATUS_OK
        );

        int32_t calibrationResult = -1;
        assert(
            VolkCoreCalibration_Start(
                calibration,
                {&calibrationResult, RecordInteger}
            ) == VOLK_CORE_STATUS_OK
        );

        platform.analogValue = 10;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        platform.analogValue = 20;
        platform.milliseconds = 15;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        platform.analogValue = 30;
        platform.milliseconds = 20;
        VolkCoreAsyncDelay_Tick(asyncDelay);

        assert(calibrationResult == 20);
        assert(!VolkCoreCalibration_IsRunning(calibration));

        VolkCoreCalibration_Destroy(calibration);
        VolkCoreAsyncDelay_Destroy(asyncDelay);
    }

    void TestPwmAndAnimator(
        MockPlatform& platform,
        const VolkCorePlatformApi& platformApi
    )
    {
        VolkCorePwmOutputConfiguration pwmConfiguration{};
        pwmConfiguration.pin = 3;
        pwmConfiguration.channel = 0;
        pwmConfiguration.timer = 0;
        pwmConfiguration.resolution_bits = 8;
        pwmConfiguration.frequency_hertz = 1000;

        VolkCorePwm* pwm = nullptr;
        assert(
            VolkCorePwm_Create(
                &platformApi,
                &pwmConfiguration,
                &pwm
            ) == VOLK_CORE_STATUS_OK
        );
        assert(VolkCorePwm_GetMaximumDuty(pwm) == 255);
        assert(
            VolkCorePwm_SetDuty(pwm, 255) ==
            VOLK_CORE_STATUS_OK
        );
        assert(
            VolkCorePwm_SetDuty(pwm, 256) ==
            VOLK_CORE_STATUS_INVALID_ARGUMENT
        );
        VolkCorePwm_Destroy(pwm);

        platform.milliseconds = 0;
        VolkCoreAsyncDelay* asyncDelay = nullptr;
        assert(
            VolkCoreAsyncDelay_Create(
                &platformApi,
                false,
                &asyncDelay
            ) == VOLK_CORE_STATUS_OK
        );

        VolkCoreValueAnimator* valueAnimator = nullptr;
        assert(
            VolkCoreValueAnimator_Create(
                asyncDelay,
                &valueAnimator
            ) == VOLK_CORE_STATUS_OK
        );

        float animatedValue = -1.0F;
        assert(
            VolkCoreValueAnimator_Animate(
                valueAnimator,
                0.0F,
                10.0F,
                100,
                VOLK_CORE_EASE_LINEAR,
                {&animatedValue, RecordValue}
            ) != 0
        );
        assert(animatedValue == 0.0F);

        platform.milliseconds = 100;
        VolkCoreAsyncDelay_Tick(asyncDelay);
        assert(animatedValue == 10.0F);
        assert(!VolkCoreValueAnimator_IsAnimating(valueAnimator));

        VolkCoreValueAnimator_Destroy(valueAnimator);
        VolkCoreAsyncDelay_Destroy(asyncDelay);
    }

    void TestAcceleratingChasePattern(
        MockPlatform& platform,
        const VolkCorePlatformApi& platformApi
    )
    {
        const uint32_t pins[] = {4, 5, 6};
        VolkCoreAcceleratingChasePatternConfiguration configuration{};
        configuration.pins = pins;
        configuration.pins_count = 3;
        configuration.start_interval_milliseconds = 100;
        configuration.interval_step_milliseconds = 20;
        configuration.fine_step_threshold_milliseconds = 40;
        configuration.fine_step_divider = 10;
        configuration.active_high = true;

        VolkCoreAcceleratingChasePattern* pattern = nullptr;
        assert(
            VolkCoreAcceleratingChasePattern_Create(
                &platformApi,
                &configuration,
                &pattern
            ) == VOLK_CORE_STATUS_OK
        );

        platform.milliseconds = 0;
        assert(
            VolkCoreAcceleratingChasePattern_Start(pattern) ==
            VOLK_CORE_STATUS_OK
        );
        assert(platform.digitalLevels[4] == 1);
        assert(platform.digitalLevels[5] == 1);
        assert(platform.digitalLevels[6] == 1);

        platform.milliseconds = 100;
        VolkCoreAcceleratingChasePattern_Tick(pattern);
        assert(platform.digitalLevels[4] == 0);
        assert(platform.digitalLevels[5] == 0);
        assert(platform.digitalLevels[6] == 0);

        platform.milliseconds = 200;
        VolkCoreAcceleratingChasePattern_Tick(pattern);
        assert(platform.digitalLevels[4] == 1);
        assert(platform.digitalLevels[5] == 0);
        assert(platform.digitalLevels[6] == 0);

        VolkCoreAcceleratingChasePattern_Destroy(pattern);
    }
}

int main()
{
    MockPlatform platform;
    const VolkCorePlatformApi platformApi =
        CreatePlatformApi(platform);

    TestAsyncDelay(platform, platformApi);
    TestBlink(platform, platformApi);
    TestButton(platform, platformApi);
    TestLdrAndCalibration(platform, platformApi);
    TestPwmAndAnimator(platform, platformApi);
    TestAcceleratingChasePattern(platform, platformApi);
    return 0;
}
