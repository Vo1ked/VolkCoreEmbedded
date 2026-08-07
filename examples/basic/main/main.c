#include <esp_log.h>

static const char* const log_tag = "basic_example";

void app_main(void)
{
    ESP_LOGI(log_tag, "ESP-IDF example started");
}
