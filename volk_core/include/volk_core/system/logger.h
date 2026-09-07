#pragma once

#include <stdbool.h>

#include "volk_core/system/log_sender.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct logger_config_t
{
    log_sender_t log_sender;
} logger_config_t;

typedef struct logger_t logger_t;

typedef struct logger_methods_t
{
    void (*log)(logger_t* logger, const char* tag, const char* text);
    void (*warning)(logger_t* logger, const char* tag, const char* text);
    void (*error)(logger_t* logger, const char* tag, const char* text);
} logger_methods_t;

struct logger_t
{
    const logger_methods_t* methods;
    logger_config_t configuration;
    bool initialized;
};

bool logger_init(logger_t* logger, const logger_config_t* configuration);
void logger_log(logger_t* logger, const char* tag, const char* text);
void logger_warning(logger_t* logger, const char* tag, const char* text);
void logger_error(logger_t* logger, const char* tag, const char* text);

#ifdef __cplusplus
}
#endif
