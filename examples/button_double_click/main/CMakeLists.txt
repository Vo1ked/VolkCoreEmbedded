idf_component_register(
    SRCS "main.c" "double_click_config.c"
    INCLUDE_DIRS "."
    REQUIRES button_state_machine button_esp logger log_sender_esp freertos
)
