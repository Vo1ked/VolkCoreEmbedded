#pragma once
void fake_esp_log(int level, const char *tag, const char *format, ...);
#define ESP_LOGI(tag, ...) fake_esp_log(0, tag, __VA_ARGS__)
#define ESP_LOGW(tag, ...) fake_esp_log(1, tag, __VA_ARGS__)
#define ESP_LOGE(tag, ...) fake_esp_log(2, tag, __VA_ARGS__)
