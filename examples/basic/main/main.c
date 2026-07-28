#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "volk_core/volk_core.h"

#define EXAMPLE_LED_PIN 2
#define EXAMPLE_BUTTON_PIN 0

static const char* LogTag = "VolkCoreExample";
static VolkCoreAsyncDelay* AsyncDelay = NULL;
static VolkCoreBlink* Blink = NULL;
static VolkCoreButton* Button = NULL;

static void OnButtonEvent(
    void* context,
    VolkCoreButtonEvent event
)
{
    (void)context;

    if (event == VOLK_CORE_BUTTON_EVENT_SHORT_PRESS)
    {
        VolkCoreBlink_Once(Blink, 150);
    }
}

static bool InitializeVolkCore(void)
{
    const VolkCorePlatformApi* platform_api =
        VolkCoreEspIdfPlatform_Get();

    VolkCoreStatus status = VolkCoreAsyncDelay_Create(
        platform_api,
        true,
        &AsyncDelay
    );
    if (status != VOLK_CORE_STATUS_OK)
    {
        ESP_LOGE(
            LogTag,
            "AsyncDelay initialization failed: %s",
            VolkCoreStatus_ToString(status)
        );
        return false;
    }

    status = VolkCoreBlink_Create(
        AsyncDelay,
        EXAMPLE_LED_PIN,
        true,
        &Blink
    );
    if (status != VOLK_CORE_STATUS_OK)
    {
        ESP_LOGE(
            LogTag,
            "Blink initialization failed: %s",
            VolkCoreStatus_ToString(status)
        );
        return false;
    }

    const VolkCoreButtonConfiguration button_configuration =
    {
        .pin = EXAMPLE_BUTTON_PIN,
        .pull = VOLK_CORE_DIGITAL_PULL_UP,
        .pressed_level = 0,
        .debounce_milliseconds = 20,
        .long_press_milliseconds = 2000,
        .enable_long_press = true
    };
    const VolkCoreButtonSubscription button_subscription =
    {
        .context = NULL,
        .callback = OnButtonEvent
    };

    status = VolkCoreButton_Create(
        platform_api,
        &button_configuration,
        button_subscription,
        &Button
    );
    if (status != VOLK_CORE_STATUS_OK)
    {
        ESP_LOGE(
            LogTag,
            "Button creation failed: %s",
            VolkCoreStatus_ToString(status)
        );
        return false;
    }

    status = VolkCoreButton_Start(Button);
    if (status != VOLK_CORE_STATUS_OK)
    {
        ESP_LOGE(
            LogTag,
            "Button start failed: %s",
            VolkCoreStatus_ToString(status)
        );
        return false;
    }

    return true;
}

void app_main(void)
{
    if (!InitializeVolkCore())
    {
        return;
    }

    while (true)
    {
        VolkCoreAsyncDelay_Tick(AsyncDelay);
        VolkCoreButton_Tick(Button);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
