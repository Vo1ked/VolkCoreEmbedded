set(VOLK_CORE_SOURCES
    "src/Animation/ValueAnimator.cpp"
    "src/Api/VolkCoreApi.cpp"
    "src/Input/Button.cpp"
    "src/Input/Calibration.cpp"
    "src/Input/Ldr.cpp"
    "src/Math/Ease.cpp"
    "src/Output/AcceleratingChasePattern.cpp"
    "src/Output/Blink.cpp"
    "src/Output/Pwm.cpp"
    "src/Platform/EspIdfPlatform.cpp"
    "src/Platform/Platform.cpp"
    "src/Timing/AsyncDelay.cpp"
)

idf_component_register(
    SRCS ${VOLK_CORE_SOURCES}
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src"
    PRIV_REQUIRES
        esp_adc
        esp_driver_gpio
        esp_driver_ledc
        esp_timer
)

target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)
target_compile_options(
    ${COMPONENT_LIB}
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

