idf_component_register(
    SRCS "rts_ds1307.c"
    INCLUDE_DIRS "../../include"
    REQUIRES i2c gpio_volk logger
)
