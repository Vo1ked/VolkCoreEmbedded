#include "volk_core/system/log_sender_esp.h"

#include <esp_log.h>

namespace
{
void send_esp_log(void* context, log_message_type_t message_type, const char* tag, const char* text)
{
    (void)context;

    switch (message_type)
    {
        case LOG_MESSAGE_TYPE_LOG:
            ESP_LOGI(tag, "%s", text);
            break;
        case LOG_MESSAGE_TYPE_WARNING:
            ESP_LOGW(tag, "%s", text);
            break;
        case LOG_MESSAGE_TYPE_ERROR:
            ESP_LOGE(tag, "%s", text);
            break;
        default:
            break;
    }
}
}

extern "C" log_sender_t log_sender_esp_create(void)
{
    return log_sender_t{nullptr, send_esp_log};
}
