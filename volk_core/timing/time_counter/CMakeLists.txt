idf_component_register(
    SRCS
        "time_counter_esp.cpp"
    INCLUDE_DIRS
        "../../include"
    REQUIRES
        esp_timer
)
