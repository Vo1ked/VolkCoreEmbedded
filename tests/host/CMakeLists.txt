cmake_minimum_required(VERSION 3.16)

project(VolkCoreEmbeddedHostTests LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(VOLK_CORE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")

add_library(
    volk_core_host
    STATIC
    "${VOLK_CORE_ROOT}/src/Animation/ValueAnimator.cpp"
    "${VOLK_CORE_ROOT}/src/Api/VolkCoreApi.cpp"
    "${VOLK_CORE_ROOT}/src/Input/Button.cpp"
    "${VOLK_CORE_ROOT}/src/Input/Calibration.cpp"
    "${VOLK_CORE_ROOT}/src/Input/Ldr.cpp"
    "${VOLK_CORE_ROOT}/src/Math/Ease.cpp"
    "${VOLK_CORE_ROOT}/src/Output/AcceleratingChasePattern.cpp"
    "${VOLK_CORE_ROOT}/src/Output/Blink.cpp"
    "${VOLK_CORE_ROOT}/src/Output/Pwm.cpp"
    "${VOLK_CORE_ROOT}/src/Platform/Platform.cpp"
    "${VOLK_CORE_ROOT}/src/Timing/AsyncDelay.cpp"
)

target_include_directories(
    volk_core_host
    PUBLIC "${VOLK_CORE_ROOT}/include"
    PRIVATE "${VOLK_CORE_ROOT}/src"
)

target_compile_options(
    volk_core_host
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
)

add_executable(
    volk_core_host_tests
    "c_header_smoke.c"
    "host_tests.cpp"
)

target_link_libraries(
    volk_core_host_tests
    PRIVATE volk_core_host
)

target_compile_options(
    volk_core_host_tests
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
)

enable_testing()
add_test(NAME volk_core_host_tests COMMAND volk_core_host_tests)

