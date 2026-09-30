idf_component_register(
    SRCS "uart_esp.c"
    INCLUDE_DIRS "../../include"
    REQUIRES uart esp_driver_uart esp_driver_gpio
)
