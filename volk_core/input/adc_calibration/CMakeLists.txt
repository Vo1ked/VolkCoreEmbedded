idf_component_register(
		SRCS "adc_calibration.c"
    INCLUDE_DIRS
        "../../include"
    REQUIRES
        async_delay
        esp_adc
        esp_driver_ledc
        subscriptions
)

