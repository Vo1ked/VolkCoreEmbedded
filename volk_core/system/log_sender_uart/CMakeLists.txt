idf_component_register(
    SRCS "log_sender_uart.c"
    INCLUDE_DIRS "../../include"
    REQUIRES uart logger freertos
)
