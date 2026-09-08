#include "volk_core/system/log_sender_stm.h"

#include <stdio.h>
#include <stdio.h>

const size_t log_message_capacity = 256U;

const char* message_type_to_string(log_message_type_t message_type)
{
    switch (message_type)
    {
        case LOG_MESSAGE_TYPE_LOG:
            return "LOG";
        case LOG_MESSAGE_TYPE_WARNING:
            return "WARNING";
        case LOG_MESSAGE_TYPE_ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

void send_stm_log(void* context, log_message_type_t message_type, const char* tag, const char* text)
{
    log_sender_stm_context_t* sender_context = (log_sender_stm_context_t*)(context);
    if (sender_context == NULL || sender_context->uart_handle == NULL)
    {
        return;
    }

    char message[log_message_capacity];
    const int character_count = snprintf(message, sizeof(message), "[%s][%s] %s\r\n", message_type_to_string(message_type), tag, text);
    if (character_count <= 0)
    {
        return;
    }

    const size_t message_length = (size_t)(character_count) < sizeof(message)
        ? (size_t)(character_count)
        : sizeof(message) - 1U;

    HAL_UART_Transmit(
        sender_context->uart_handle,
        (uint8_t*)(message),
        (uint16_t)(message_length),
        sender_context->timeout_milliseconds);
}


log_sender_t log_sender_stm_create(log_sender_stm_context_t* context)
{
    return log_sender_t{context, send_stm_log};
}
