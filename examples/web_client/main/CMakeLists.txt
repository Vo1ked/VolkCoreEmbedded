idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES web web_esp logger log_sender_esp nvs_flash
)
