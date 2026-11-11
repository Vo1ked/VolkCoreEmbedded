idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES logger log_sender_esp log_sender_uart uart_esp freertos
)
