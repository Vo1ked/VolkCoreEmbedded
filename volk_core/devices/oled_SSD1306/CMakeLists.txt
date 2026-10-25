idf_component_register(
    SRCS "oled_SSD1306.c"
    INCLUDE_DIRS "../../include"
    REQUIRES i2c gpio_volk logger
)
