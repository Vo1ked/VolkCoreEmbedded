# VolkCoreEmbedded

Reusable ESP-IDF components with C-compatible public APIs and optional C++ wrappers.

## Repository structure

```text
components/
├── animation/
├── button_state_machine/
├── input/
├── math/
├── output/
├── subscriptions/
└── timing/
examples/
└── basic/
```

Each directory directly inside `components` is an independent ESP-IDF component with its own `CMakeLists.txt`, private sources in `src`, and public headers in `include`.

## Add to another ESP-IDF project

Add this repository as a Git submodule:

```bash
git submodule add git@github.com:Vo1ked/VolkCoreEmbedded.git external/VolkCoreEmbedded
```

Add the component collection before including ESP-IDF's `project.cmake`:

```cmake
cmake_minimum_required(VERSION 3.16)

set(
    EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/external/VolkCoreEmbedded/components"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(my_esp_idf_project)
```

Then declare only the components used by the application in `main/CMakeLists.txt`:

```cmake
idf_component_register(
    SRCS
        "main.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        animation
        button_state_machine
        input
        math
        output
        subscriptions
        timing
)
```

See `examples/basic` for declarations and minimal C usage of every component.
