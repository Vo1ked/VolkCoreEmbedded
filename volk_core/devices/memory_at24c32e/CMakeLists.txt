idf_component_register(
    SRCS "memory_at24c32e.c"
    INCLUDE_DIRS "../../include"
    REQUIRES i2c gpio_volk logger
)
