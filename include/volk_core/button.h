#pragma once

#include <stdbool.h>
#include <stddef.h>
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

typedef struct VolkCoreButton VolkCoreButton;
typedef uint16_t VolkCoreButtonStateId;
typedef uint16_t VolkCoreButtonEventId;

#define VOLK_CORE_INVALID_BUTTON_STATE_ID UINT16_MAX
#define VOLK_CORE_INVALID_BUTTON_EVENT_ID UINT16_MAX

typedef void (*VolkCoreButtonStateCallback)(
    void* context,
    VolkCoreButton* button
);

typedef void (*VolkCoreButtonStateTickCallback)(
    void* context,
    VolkCoreButton* button,
    uint64_t current_milliseconds
);

typedef struct VolkCoreButtonStateDefinition
{
    VolkCoreButtonStateId state_id;
    void* context;
    VolkCoreButtonStateCallback on_enter;
    VolkCoreButtonStateTickCallback on_tick;
    VolkCoreButtonStateCallback on_exit;
} VolkCoreButtonStateDefinition;

typedef struct VolkCoreButtonStateTransition
{
    VolkCoreButtonStateId source_state_id;
    VolkCoreButtonEventId event_id;
    VolkCoreButtonStateId target_state_id;
} VolkCoreButtonStateTransition;

typedef struct VolkCoreButtonStateGraphConfiguration
{
    const VolkCoreButtonStateDefinition* state_definitions;
    size_t state_definitions_count;
    const VolkCoreButtonStateTransition* transitions;
    size_t transitions_count;
    VolkCoreButtonStateId start_state_id;
} VolkCoreButtonStateGraphConfiguration;

typedef void (*VolkCoreButtonEventCallback)(
    void* context,
    VolkCoreButtonEvent event
);

typedef struct VolkCoreButtonSubscription
{
    void* context;
    VolkCoreButtonEventCallback callback;
} VolkCoreButtonSubscription;

VolkCoreStatus VolkCoreButton_Create(
    const VolkCorePlatformApi* platform_api,
    const VolkCoreButtonConfiguration* configuration,
    VolkCoreButtonSubscription subscription,
    VolkCoreButton** output_button
);

VolkCoreStatus VolkCoreButton_ConfigureStateGraph(
    VolkCoreButton* button,
    const VolkCoreButtonStateGraphConfiguration* configuration
);

void VolkCoreButton_Destroy(VolkCoreButton* button);

VolkCoreStatus VolkCoreButton_Start(VolkCoreButton* button);

void VolkCoreButton_Stop(VolkCoreButton* button);

void VolkCoreButton_Tick(VolkCoreButton* button);

bool VolkCoreButton_IsPressed(const VolkCoreButton* button);

bool VolkCoreButton_SetState(
    VolkCoreButton* button,
    VolkCoreButtonStateId state_id
);

bool VolkCoreButton_RequestEvent(
    VolkCoreButton* button,
    VolkCoreButtonEventId event_id
);

VolkCoreButtonStateId VolkCoreButton_GetCurrentStateId(
    const VolkCoreButton* button
);

VolkCoreButtonEventId VolkCoreButton_GetCurrentEventId(
    const VolkCoreButton* button
);

#ifdef __cplusplus
}
#endif
