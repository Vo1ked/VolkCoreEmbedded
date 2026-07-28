#include "volk_core/volk_core.h"

#include <new>

#include "Animation/ValueAnimator.hpp"
#include "Input/Button.hpp"
#include "Input/Calibration.hpp"
#include "Input/Ldr.hpp"
#include "Math/Ease.hpp"
#include "Output/AcceleratingChasePattern.hpp"
#include "Output/Blink.hpp"
#include "Output/Pwm.hpp"
#include "Timing/AsyncDelay.hpp"

struct VolkCoreAsyncDelay
{
public:
    VolkCoreAsyncDelay(
        const VolkCorePlatformApi& platformApi,
        bool enableLogs
    )
        : instance(platformApi, enableLogs)
    {
    }

    AsyncDelay instance;
};

struct VolkCoreValueAnimator
{
public:
    explicit VolkCoreValueAnimator(AsyncDelay& asyncDelay)
        : instance(asyncDelay)
    {
    }

    ValueAnimator instance;
};

struct VolkCoreBlink
{
public:
    VolkCoreBlink(
        AsyncDelay& asyncDelay,
        uint32_t pin,
        bool activeHigh
    )
        : instance(asyncDelay, pin, activeHigh)
    {
    }

    Blink instance;
};

struct VolkCorePwm
{
public:
    VolkCorePwm(
        const VolkCorePlatformApi& platformApi,
        const VolkCorePwmOutputConfiguration& configuration
    )
        : instance(platformApi, configuration)
    {
    }

    Pwm instance;
};

struct VolkCoreLdr
{
public:
    VolkCoreLdr(
        AsyncDelay& asyncDelay,
        const VolkCoreLdrConfiguration& configuration
    )
        : instance(asyncDelay, configuration)
    {
    }

    Ldr instance;
};

struct VolkCoreCalibration
{
public:
    VolkCoreCalibration(
        AsyncDelay& asyncDelay,
        const VolkCoreCalibrationConfiguration& configuration
    )
        : instance(asyncDelay, configuration)
    {
    }

    Calibration instance;
};

struct VolkCoreButton
{
public:
    VolkCoreButton(
        const VolkCorePlatformApi& platformApi,
        const VolkCoreButtonConfiguration& configuration,
        VolkCoreButtonSubscription subscription
    )
        : instance(platformApi, configuration, subscription)
    {
        instance.SetPublicHandle(this);
    }

    Button instance;
};

struct VolkCoreAcceleratingChasePattern
{
public:
    VolkCoreAcceleratingChasePattern(
        const VolkCorePlatformApi& platformApi,
        const VolkCoreAcceleratingChasePatternConfiguration&
            configuration
    )
        : instance(platformApi, configuration)
    {
    }

    AcceleratingChasePattern instance;
};

extern "C"
{
const char* VolkCoreStatus_ToString(VolkCoreStatus status)
{
    switch (status)
    {
        case VOLK_CORE_STATUS_OK:
            return "OK";

        case VOLK_CORE_STATUS_INVALID_ARGUMENT:
            return "Invalid argument";

        case VOLK_CORE_STATUS_NOT_INITIALIZED:
            return "Not initialized";

        case VOLK_CORE_STATUS_ALREADY_INITIALIZED:
            return "Already initialized";

        case VOLK_CORE_STATUS_CAPACITY_REACHED:
            return "Capacity reached";

        case VOLK_CORE_STATUS_NOT_FOUND:
            return "Not found";

        case VOLK_CORE_STATUS_NOT_SUPPORTED:
            return "Not supported";

        case VOLK_CORE_STATUS_PLATFORM_ERROR:
            return "Platform error";

        case VOLK_CORE_STATUS_OUT_OF_MEMORY:
            return "Out of memory";
    }

    return "Unknown status";
}

VolkCoreStatus VolkCoreAsyncDelay_Create(
    const VolkCorePlatformApi* platformApi,
    bool enableLogs,
    VolkCoreAsyncDelay** outputAsyncDelay
)
{
    if (
        platformApi == nullptr ||
        outputAsyncDelay == nullptr ||
        platformApi->get_milliseconds == nullptr
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    *outputAsyncDelay = new (std::nothrow) VolkCoreAsyncDelay(
        *platformApi,
        enableLogs
    );

    return *outputAsyncDelay == nullptr
        ? VOLK_CORE_STATUS_OUT_OF_MEMORY
        : VOLK_CORE_STATUS_OK;
}

void VolkCoreAsyncDelay_Destroy(
    VolkCoreAsyncDelay* asyncDelay
)
{
    delete asyncDelay;
}

uint32_t VolkCoreAsyncDelay_ScheduleOnce(
    VolkCoreAsyncDelay* asyncDelay,
    uint64_t delayMilliseconds,
    VolkCoreSubscription subscription,
    const char* name
)
{
    if (asyncDelay == nullptr)
    {
        return 0;
    }

    return asyncDelay->instance.ScheduleOnce(
        delayMilliseconds,
        subscription,
        name
    );
}

uint32_t VolkCoreAsyncDelay_ScheduleEvery(
    VolkCoreAsyncDelay* asyncDelay,
    uint64_t intervalMilliseconds,
    VolkCoreSubscription subscription,
    const char* name
)
{
    if (asyncDelay == nullptr)
    {
        return 0;
    }

    return asyncDelay->instance.ScheduleEvery(
        intervalMilliseconds,
        subscription,
        name
    );
}

bool VolkCoreAsyncDelay_Unsubscribe(
    VolkCoreAsyncDelay* asyncDelay,
    uint32_t subscriptionId
)
{
    return
        asyncDelay != nullptr &&
        asyncDelay->instance.Unsubscribe(subscriptionId);
}

void VolkCoreAsyncDelay_Tick(VolkCoreAsyncDelay* asyncDelay)
{
    if (asyncDelay != nullptr)
    {
        asyncDelay->instance.Tick();
    }
}

uint64_t VolkCoreAsyncDelay_GetMilliseconds(
    const VolkCoreAsyncDelay* asyncDelay
)
{
    return asyncDelay == nullptr
        ? 0
        : asyncDelay->instance.GetMilliseconds();
}

double VolkCoreEase_Get(
    double input,
    VolkCoreEaseType curve
)
{
    return Ease::Get(input, curve);
}

VolkCoreStatus VolkCoreValueAnimator_Create(
    VolkCoreAsyncDelay* asyncDelay,
    VolkCoreValueAnimator** outputValueAnimator
)
{
    if (
        asyncDelay == nullptr ||
        outputValueAnimator == nullptr
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    *outputValueAnimator =
        new (std::nothrow) VolkCoreValueAnimator(
            asyncDelay->instance
        );

    return *outputValueAnimator == nullptr
        ? VOLK_CORE_STATUS_OUT_OF_MEMORY
        : VOLK_CORE_STATUS_OK;
}

void VolkCoreValueAnimator_Destroy(
    VolkCoreValueAnimator* valueAnimator
)
{
    delete valueAnimator;
}

uint32_t VolkCoreValueAnimator_Animate(
    VolkCoreValueAnimator* valueAnimator,
    float startValue,
    float targetValue,
    uint64_t durationMilliseconds,
    VolkCoreEaseType curve,
    VolkCoreValueSubscription onChange
)
{
    if (valueAnimator == nullptr)
    {
        return 0;
    }

    return valueAnimator->instance.Animate(
        startValue,
        targetValue,
        durationMilliseconds,
        curve,
        onChange
    );
}

void VolkCoreValueAnimator_Stop(
    VolkCoreValueAnimator* valueAnimator
)
{
    if (valueAnimator != nullptr)
    {
        valueAnimator->instance.Stop();
    }
}

bool VolkCoreValueAnimator_IsAnimating(
    const VolkCoreValueAnimator* valueAnimator
)
{
    return
        valueAnimator != nullptr &&
        valueAnimator->instance.IsAnimating();
}

VolkCoreStatus VolkCoreBlink_Create(
    VolkCoreAsyncDelay* asyncDelay,
    uint32_t pin,
    bool activeHigh,
    VolkCoreBlink** outputBlink
)
{
    if (asyncDelay == nullptr || outputBlink == nullptr)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    VolkCoreBlink* const blink =
        new (std::nothrow) VolkCoreBlink(
            asyncDelay->instance,
            pin,
            activeHigh
        );
    if (blink == nullptr)
    {
        return VOLK_CORE_STATUS_OUT_OF_MEMORY;
    }

    const VolkCoreStatus initializeStatus =
        blink->instance.Initialize();
    if (initializeStatus != VOLK_CORE_STATUS_OK)
    {
        delete blink;
        return initializeStatus;
    }

    *outputBlink = blink;
    return VOLK_CORE_STATUS_OK;
}

void VolkCoreBlink_Destroy(VolkCoreBlink* blink)
{
    delete blink;
}

uint32_t VolkCoreBlink_Once(
    VolkCoreBlink* blink,
    uint64_t onMilliseconds
)
{
    return blink == nullptr
        ? 0
        : blink->instance.Once(onMilliseconds);
}

uint32_t VolkCoreBlink_Repeat(
    VolkCoreBlink* blink,
    uint32_t repeatCount,
    uint64_t onMilliseconds,
    uint64_t offMilliseconds
)
{
    return blink == nullptr
        ? 0
        : blink->instance.Repeat(
            repeatCount,
            onMilliseconds,
            offMilliseconds
        );
}

uint32_t VolkCoreBlink_Loop(
    VolkCoreBlink* blink,
    uint64_t onMilliseconds,
    uint64_t offMilliseconds
)
{
    return blink == nullptr
        ? 0
        : blink->instance.Loop(
            onMilliseconds,
            offMilliseconds
        );
}

void VolkCoreBlink_Stop(VolkCoreBlink* blink)
{
    if (blink != nullptr)
    {
        blink->instance.Stop();
    }
}

VolkCoreStatus VolkCoreBlink_SetState(
    VolkCoreBlink* blink,
    VolkCoreBlinkState state
)
{
    return blink == nullptr
        ? VOLK_CORE_STATUS_INVALID_ARGUMENT
        : blink->instance.SetState(state);
}

VolkCoreBlinkState VolkCoreBlink_GetState(
    const VolkCoreBlink* blink
)
{
    return blink == nullptr
        ? VOLK_CORE_BLINK_DISABLED
        : blink->instance.GetState();
}

VolkCoreStatus VolkCorePwm_Create(
    const VolkCorePlatformApi* platformApi,
    const VolkCorePwmOutputConfiguration* configuration,
    VolkCorePwm** outputPwm
)
{
    if (
        platformApi == nullptr ||
        configuration == nullptr ||
        outputPwm == nullptr
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    VolkCorePwm* const pwm = new (std::nothrow) VolkCorePwm(
        *platformApi,
        *configuration
    );
    if (pwm == nullptr)
    {
        return VOLK_CORE_STATUS_OUT_OF_MEMORY;
    }

    const VolkCoreStatus initializeStatus =
        pwm->instance.Initialize();
    if (initializeStatus != VOLK_CORE_STATUS_OK)
    {
        delete pwm;
        return initializeStatus;
    }

    *outputPwm = pwm;
    return VOLK_CORE_STATUS_OK;
}

void VolkCorePwm_Destroy(VolkCorePwm* pwm)
{
    delete pwm;
}

VolkCoreStatus VolkCorePwm_SetDuty(
    VolkCorePwm* pwm,
    uint32_t duty
)
{
    return pwm == nullptr
        ? VOLK_CORE_STATUS_INVALID_ARGUMENT
        : pwm->instance.SetDuty(duty);
}

uint32_t VolkCorePwm_GetMaximumDuty(
    const VolkCorePwm* pwm
)
{
    return pwm == nullptr
        ? 0
        : pwm->instance.GetMaximumDuty();
}

VolkCoreStatus VolkCoreLdr_Create(
    VolkCoreAsyncDelay* asyncDelay,
    const VolkCoreLdrConfiguration* configuration,
    VolkCoreLdr** outputLdr
)
{
    if (
        asyncDelay == nullptr ||
        configuration == nullptr ||
        outputLdr == nullptr
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    VolkCoreLdr* const ldr = new (std::nothrow) VolkCoreLdr(
        asyncDelay->instance,
        *configuration
    );
    if (ldr == nullptr)
    {
        return VOLK_CORE_STATUS_OUT_OF_MEMORY;
    }

    const VolkCoreStatus initializeStatus =
        ldr->instance.Initialize();
    if (initializeStatus != VOLK_CORE_STATUS_OK)
    {
        delete ldr;
        return initializeStatus;
    }

    *outputLdr = ldr;
    return VOLK_CORE_STATUS_OK;
}

void VolkCoreLdr_Destroy(VolkCoreLdr* ldr)
{
    delete ldr;
}

VolkCoreStatus VolkCoreLdr_Start(
    VolkCoreLdr* ldr,
    VolkCoreValueSubscription onValueChanged
)
{
    return ldr == nullptr
        ? VOLK_CORE_STATUS_INVALID_ARGUMENT
        : ldr->instance.Start(onValueChanged);
}

void VolkCoreLdr_Stop(VolkCoreLdr* ldr)
{
    if (ldr != nullptr)
    {
        ldr->instance.Stop();
    }
}

VolkCoreStatus VolkCoreLdr_Read(
    VolkCoreLdr* ldr,
    int32_t* outputRawValue
)
{
    if (ldr == nullptr || outputRawValue == nullptr)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    return ldr->instance.Read(*outputRawValue);
}

VolkCoreStatus VolkCoreCalibration_Create(
    VolkCoreAsyncDelay* asyncDelay,
    const VolkCoreCalibrationConfiguration* configuration,
    VolkCoreCalibration** outputCalibration
)
{
    if (
        asyncDelay == nullptr ||
        configuration == nullptr ||
        outputCalibration == nullptr
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    VolkCoreCalibration* const calibration =
        new (std::nothrow) VolkCoreCalibration(
            asyncDelay->instance,
            *configuration
        );
    if (calibration == nullptr)
    {
        return VOLK_CORE_STATUS_OUT_OF_MEMORY;
    }

    const VolkCoreStatus initializeStatus =
        calibration->instance.Initialize();
    if (initializeStatus != VOLK_CORE_STATUS_OK)
    {
        delete calibration;
        return initializeStatus;
    }

    *outputCalibration = calibration;
    return VOLK_CORE_STATUS_OK;
}

void VolkCoreCalibration_Destroy(
    VolkCoreCalibration* calibration
)
{
    delete calibration;
}

VolkCoreStatus VolkCoreCalibration_Start(
    VolkCoreCalibration* calibration,
    VolkCoreIntegerSubscription onCompleted
)
{
    return calibration == nullptr
        ? VOLK_CORE_STATUS_INVALID_ARGUMENT
        : calibration->instance.Start(onCompleted);
}

void VolkCoreCalibration_Stop(
    VolkCoreCalibration* calibration
)
{
    if (calibration != nullptr)
    {
        calibration->instance.Stop();
    }
}

bool VolkCoreCalibration_IsRunning(
    const VolkCoreCalibration* calibration
)
{
    return
        calibration != nullptr &&
        calibration->instance.IsRunning();
}

VolkCoreStatus VolkCoreButton_Create(
    const VolkCorePlatformApi* platformApi,
    const VolkCoreButtonConfiguration* configuration,
    VolkCoreButtonSubscription subscription,
    VolkCoreButton** outputButton
)
{
    if (
        platformApi == nullptr ||
        configuration == nullptr ||
        outputButton == nullptr
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    *outputButton = new (std::nothrow) VolkCoreButton(
        *platformApi,
        *configuration,
        subscription
    );

    return *outputButton == nullptr
        ? VOLK_CORE_STATUS_OUT_OF_MEMORY
        : VOLK_CORE_STATUS_OK;
}

VolkCoreStatus VolkCoreButton_ConfigureStateGraph(
    VolkCoreButton* button,
    const VolkCoreButtonStateGraphConfiguration* configuration
)
{
    if (button == nullptr || configuration == nullptr)
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    return button->instance.ConfigureStateGraph(*configuration);
}

void VolkCoreButton_Destroy(VolkCoreButton* button)
{
    delete button;
}

VolkCoreStatus VolkCoreButton_Start(VolkCoreButton* button)
{
    return button == nullptr
        ? VOLK_CORE_STATUS_INVALID_ARGUMENT
        : button->instance.Start();
}

void VolkCoreButton_Stop(VolkCoreButton* button)
{
    if (button != nullptr)
    {
        button->instance.Stop();
    }
}

void VolkCoreButton_Tick(VolkCoreButton* button)
{
    if (button != nullptr)
    {
        button->instance.Tick();
    }
}

bool VolkCoreButton_IsPressed(const VolkCoreButton* button)
{
    return
        button != nullptr &&
        button->instance.IsPressed();
}

bool VolkCoreButton_SetState(
    VolkCoreButton* button,
    VolkCoreButtonStateId stateId
)
{
    return
        button != nullptr &&
        button->instance.SetState(stateId);
}

bool VolkCoreButton_RequestEvent(
    VolkCoreButton* button,
    VolkCoreButtonEventId eventId
)
{
    return
        button != nullptr &&
        button->instance.RequestEvent(eventId);
}

VolkCoreButtonStateId VolkCoreButton_GetCurrentStateId(
    const VolkCoreButton* button
)
{
    return button == nullptr
        ? VOLK_CORE_INVALID_BUTTON_STATE_ID
        : button->instance.GetCurrentStateId();
}

VolkCoreButtonEventId VolkCoreButton_GetCurrentEventId(
    const VolkCoreButton* button
)
{
    return button == nullptr
        ? VOLK_CORE_INVALID_BUTTON_EVENT_ID
        : button->instance.GetCurrentEventId();
}

VolkCoreStatus VolkCoreAcceleratingChasePattern_Create(
    const VolkCorePlatformApi* platformApi,
    const VolkCoreAcceleratingChasePatternConfiguration* configuration,
    VolkCoreAcceleratingChasePattern** outputPattern
)
{
    if (
        platformApi == nullptr ||
        configuration == nullptr ||
        configuration->pins == nullptr ||
        configuration->pins_count == 0 ||
        outputPattern == nullptr
    )
    {
        return VOLK_CORE_STATUS_INVALID_ARGUMENT;
    }

    VolkCoreAcceleratingChasePattern* const pattern =
        new (std::nothrow) VolkCoreAcceleratingChasePattern(
            *platformApi,
            *configuration
        );
    if (pattern == nullptr)
    {
        return VOLK_CORE_STATUS_OUT_OF_MEMORY;
    }

    const VolkCoreStatus initializeStatus =
        pattern->instance.Initialize();
    if (initializeStatus != VOLK_CORE_STATUS_OK)
    {
        delete pattern;
        return initializeStatus;
    }

    *outputPattern = pattern;
    return VOLK_CORE_STATUS_OK;
}

void VolkCoreAcceleratingChasePattern_Destroy(
    VolkCoreAcceleratingChasePattern* pattern
)
{
    delete pattern;
}

VolkCoreStatus VolkCoreAcceleratingChasePattern_Start(
    VolkCoreAcceleratingChasePattern* pattern
)
{
    return pattern == nullptr
        ? VOLK_CORE_STATUS_INVALID_ARGUMENT
        : pattern->instance.Start();
}

void VolkCoreAcceleratingChasePattern_Stop(
    VolkCoreAcceleratingChasePattern* pattern
)
{
    if (pattern != nullptr)
    {
        pattern->instance.Stop();
    }
}

void VolkCoreAcceleratingChasePattern_Tick(
    VolkCoreAcceleratingChasePattern* pattern
)
{
    if (pattern != nullptr)
    {
        pattern->instance.Tick();
    }
}
}
