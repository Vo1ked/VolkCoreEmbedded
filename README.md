# VolkCoreEmbedded

VolkCoreEmbedded is an ESP-IDF 5.5.4 component with a C-compatible
public API and a C++17 implementation.

The migration branch intentionally has no Arduino Core or PlatformIO
dependency. Time, GPIO, ADC, interrupts, PWM, and logging are accessed
through `VolkCorePlatformApi`. The included implementation uses native
ESP-IDF drivers, while another platform can provide the same function
table without changing the core modules.

## Requirements

- ESP-IDF `>=5.5.4,<6.0.0`
- ESP32-S3 for the included example
- C11 for a C application
- C++17 for the component implementation

## Add the component to an Espressif IDE project

From the project root:

```bash
git submodule add -b espif_migration \
    git@github.com:Vo1ked/VolkCoreEmbedded.git \
    components/volk_core_embedded
```

The component is detected through its root `CMakeLists.txt`.
`platformio.ini`, `library.json`, and Arduino compatibility components
are not required.

In a C source file:

```c
#include "volk_core/volk_core.h"

static VolkCoreAsyncDelay* AsyncDelay = NULL;

void app_main(void)
{
    const VolkCorePlatformApi* platform_api =
        VolkCoreEspIdfPlatform_Get();

    VolkCoreStatus status = VolkCoreAsyncDelay_Create(
        platform_api,
        false,
        &AsyncDelay
    );

    if (status != VOLK_CORE_STATUS_OK)
    {
        return;
    }

    while (true)
    {
        VolkCoreAsyncDelay_Tick(AsyncDelay);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
```

All public headers under `include/volk_core/` can be compiled as C.
They contain no C++ classes, references, templates, namespaces, or
Arduino types. C++ classes and ESP-IDF-specific implementation details
remain private inside `src/`.

## Modules

- `AsyncDelay`: one-shot and repeated non-blocking callbacks
- `ValueAnimator`: time-based values with ten easing curves
- `Blink`: one-shot, repeated, and continuous GPIO blinking
- `Button`: interrupt-assisted input with debounce, short press, and
  long press events plus an optional external state graph
- `Ldr`: periodic or immediate ADC oneshot reads
- `Calibration`: asynchronous averaging of ADC samples
- `Pwm`: native LEDC timer and channel control
- `AcceleratingChasePattern`: non-blocking multi-output pattern

FreeRTOS tasks are deliberately not created inside these modules. Call
their `Tick` functions from the application task that owns them. Use
separate FreeRTOS tasks only for larger independent application
processes.

### Custom button state graph

`VolkCoreButton_ConfigureStateGraph()` accepts C arrays of state
definitions and transitions. State IDs are caller-owned and may start
at `0`. The standard button events use IDs `0..3`; custom event IDs can
follow them.

State callbacks receive the public button handle, so they can call:

```c
VolkCoreButton_RequestEvent(button, custom_event_id);
VolkCoreButton_SetState(button, target_state_id);
```

Configure the graph before `VolkCoreButton_Start()`. The configuration
arrays are copied by the component; callback context pointers remain
owned by the application.

## ESP-IDF implementation

The provided adapter uses:

- `esp_timer_get_time()` for monotonic time
- `gpio_config()`, `gpio_set_level()`, and per-pin GPIO ISR handlers
- ADC oneshot handles shared per ADC unit
- LEDC low-speed timers and channels
- `ESP_LOGx` for optional logs

ADC input is selected from the configured GPIO with
`adc_oneshot_io_to_channel()`. Invalid ADC pins return
`VOLK_CORE_STATUS_NOT_FOUND` instead of silently returning a value.

## API ownership

Functions ending in `_Create` allocate an opaque handle. Destroy it
with the matching `_Destroy` function. Destroy dependent objects before
their `VolkCoreAsyncDelay`.

Example:

```c
VolkCoreBlink_Destroy(blink);
VolkCoreAsyncDelay_Destroy(async_delay);
```

## Build the example

The example entry point is a real `main.c`:

```bash
idf.py -C examples/basic set-target esp32s3
idf.py -C examples/basic build
```

Change `EXAMPLE_LED_PIN` and `EXAMPLE_BUTTON_PIN` for the actual board
wiring.

## Host validation

The `tests/host` target checks:

- every public header under C11;
- the core under C++17 with strict warnings;
- `AsyncDelay`, `Blink`, and button debounce/long-press behavior with
  a mock platform.

```bash
cmake -S tests/host -B build/host
cmake --build build/host
ctest --test-dir build/host --output-on-failure
```
