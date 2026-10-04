# VolkCoreEmbedded

Reusable ESP-IDF components with C-compatible public APIs and optional C++ wrappers.

## Repository structure

```text
volk_core/
├── include/
│   └── volk_core/
│       ├── animation/
│       ├── communication/
│       ├── input/
│       ├── math/
│       ├── output/
│       ├── subscriptions/
│       └── timing/
├── animation/
│   └── value_animator/
├── communication/
│   ├── uart/
│   ├── uart_esp/
│   └── uart_stm/
├── input/
│   ├── button_esp/
│   ├── button_stm/
│   ├── button_state_machine/
│   └── potentiometer/
├── math/
│   ├── clamp/
│   ├── ease/
│   └── map/
├── output/
│   ├── blink/
│   ├── pwm/
│   └── pwm_esp/
├── subscriptions/
│   └── subscriptions/
└── timing/
    ├── async_delay/
    └── time_counter/
```

ESP-compatible leaf directories are independent ESP-IDF components with their own `CMakeLists.txt`.
STM-only adapters are added directly to the STM project and are excluded from ESP-IDF builds.
All public headers share one include root and use the `volk_core/<category>/<header>` namespace.

## Add to another ESP-IDF project

Add this repository as a Git submodule:

```bash
git submodule add git@github.com:Vo1ked/VolkCoreEmbedded.git external/VolkCoreEmbedded
```

Include the component collection and restrict the initial component set before ESP-IDF's `project.cmake`:

```cmake
cmake_minimum_required(VERSION 3.16)

include(
    "${CMAKE_CURRENT_LIST_DIR}/VolkCoreEmbedded/volk_core.cmake"
)

set(COMPONENTS main)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(my_esp_idf_project)
```

Declare only the components used by the application:

```cmake
idf_component_register(
    SRCS
        "main.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        async_delay
        potentiometer
)
```

ESP-IDF will add these components and their transitive dependencies to the build.
Other discovered VolkCore components will not be compiled.

Platform-independent components use adapters for hardware access. For example,
`pwm` contains only portable C logic, while `pwm_esp` implements its adapter
with the ESP-IDF LEDC driver.

Include public headers through their namespace:

```c
#include "volk_core/input/potentiometer.h"
#include "volk_core/timing/async_delay.h"
```

See `examples/basic` for component declarations and minimal C usage.

See [examples/uart_counter](examples/uart_counter/README.md) for a standalone
ESP32-S3 UART counter exchange with receive/transmit callbacks and logging.

UART lives in `communication`; see [its documentation](volk_core/communication/uart/README.md)
for packet sizes, callbacks, platform adapters and optional logging through the existing `logger`.

The [button state machine](volk_core/input/button_state_machine/README.md) is portable C
with ESP32 and STM32F4 adapters. GPIO interrupts capture edges; state callbacks
handle debounce and gestures in `tick()` using a shared mutable context. Basic and
long-press graphs are supplied separately. The machine and edge queue use static
storage. See [examples/button_double_click](examples/button_double_click/README.md)
for custom states and project parameters passed through `state_context.user_data`.
