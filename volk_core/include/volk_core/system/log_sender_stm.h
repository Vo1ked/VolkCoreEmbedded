#pragma once

#include <stdint.h>

#include "stm32f4xx_hal.h"
#include "volk_core/system/log_sender.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct log_sender_stm_context_t
{
    UART_HandleTypeDef* uart_handle;
    uint32_t timeout_milliseconds;
} log_sender_stm_context_t;

log_sender_t log_sender_stm_create(log_sender_stm_context_t* context);

#ifdef __cplusplus
}
#endif
