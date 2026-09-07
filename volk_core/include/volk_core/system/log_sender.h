#pragma once

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum log_message_type_t
{
    LOG_MESSAGE_TYPE_LOG = 0,
    LOG_MESSAGE_TYPE_WARNING,
    LOG_MESSAGE_TYPE_ERROR
} log_message_type_t;

typedef void (*log_send_callback_t)(void* context, log_message_type_t message_type, const char* tag, const char* text);

typedef struct log_sender_t
{
    void* context;
    log_send_callback_t send;
} log_sender_t;

#ifdef __cplusplus
}
#endif
