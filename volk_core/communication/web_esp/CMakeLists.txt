idf_component_register(
    SRCS "web_esp.c"
    INCLUDE_DIRS "../../include"
    REQUIRES web esp_event esp_netif freertos
    PRIV_REQUIRES esp_http_client esp_wifi esp_timer mbedtls
)
