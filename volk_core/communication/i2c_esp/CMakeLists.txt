idf_component_register(
    SRCS "i2c_esp.c"
    INCLUDE_DIRS "../../include"
    REQUIRES i2c esp_driver_i2c esp_driver_gpio
)
