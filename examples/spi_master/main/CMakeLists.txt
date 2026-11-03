idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES spi spi_esp logger log_sender_esp
)
