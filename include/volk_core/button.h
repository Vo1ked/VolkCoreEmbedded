#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "volk_core/platform.h"
#include "volk_core/status.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum VolkCoreButtonEvent
{
    VOLK_CORE_BUTTON_EVENT_PRESSED = 0,
    VOLK_CORE_BUTTON_EVENT_RELEASED = 1,
    VOLK_CORE_BUTTON_EVENT_SHORT_PRESS = 2,
    VOLK_CORE_BUTTON_EVENT_LONG_PRESS = 3
} VolkCoreButtonEvent;

typedef struct VolkCoreButtonConfiguration
{
    uint32_t pin;
    VolkCoreDigitalPull pull;
    int32_t pressed_level;
    uint64_t debounce_milliseconds;
    uint64_t long_press_milliseconds;
    bool enable_long_press;
} VolkCoreButtonConfiguration;

typedef void (*VolkCoreButtonEventCallback)(
    void* context,
    VolkCoreButtonEvent event
);

typedef struct VolkCoreButtonSubscription
{
    void* context;
    VolkCoreButtonEventCallback callback;
} VolkCoreButtonSubscription;

typedef struct VolkCoreButton VolkCoreButton;

VolkCoreStatus VolkCoreButton_Create(
    const VolkCorePlatformApi* platform_api,
    const VolkCoreButtonConfiguration* configuration,
    VolkCoreButtonSubscription subscription,
    VolkCoreButton** output_button
);

void VolkCoreButton_Destroy(VolkCoreButton* button);

VolkCoreStatus VolkCoreButton_Start(VolkCoreButton* button);

void VolkCoreButton_Stop(VolkCoreButton* button);

void VolkCoreButton_Tick(VolkCoreButton* button);

bool VolkCoreButton_IsPressed(const VolkCoreButton* button);

#ifdef __cplusplus
}
#endif

