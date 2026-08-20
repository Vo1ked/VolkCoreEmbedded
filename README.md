# VolkCoreEmbedded

Reusable ESP-IDF components with C-compatible public APIs and optional C++ wrappers.

## Repository structure

```text
components/
└── volk_core/
    ├── animation/
    │   └── value_animator/
    ├── input/
    │   ├── button_state_machine/
    │   ├── callibration/
    │   ├── ldr/
    │   └── potentiometer/
    ├── math/
    │   ├── clamp/
    │   ├── ease/
    │   └── map/
    ├── output/
    │   ├── blink/
    │   └── pwm/
    ├── subscriptions/
    │   └── subscriptions/
    └── timing/
        ├── async_delay/
        └── time_counter/
```

Each leaf directory is an independent ESP-IDF component with its own `CMakeLists.txt`.
Public headers use the common `volk_core/<category>/<header>` namespace.

## Add to another ESP-IDF project

Add this repository as a Git submodule:

```bash
git submodule add git@github.com:Vo1ked/VolkCoreEmbedded.git external/VolkCoreEmbedded
```

Include the component collection before ESP-IDF's `project.cmake`:

```cmake
cmake_minimum_required(VERSION 3.16)

include(
    "${CMAKE_CURRENT_LIST_DIR}/external/VolkCoreEmbedded/volk_core.cmake"
)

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

Include public headers through their namespace:

```c
#include "volk_core/input/potentiometer.h"
#include "volk_core/timing/async_delay.h"
```

See `examples/basic` for component declarations and minimal C usage.
