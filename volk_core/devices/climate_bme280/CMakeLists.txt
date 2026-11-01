idf_component_register(
    SRCS "climate_bme280.c"
    INCLUDE_DIRS "../../include"
    REQUIRES spi time_counter logger
)
