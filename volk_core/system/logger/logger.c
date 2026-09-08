#include "volk_core/system/logger.h"
#include <stdbool.h>
#include <stdio.h>

const char* default_log_tag = "logger";

void send(logger_t* logger, log_message_type_t message_type, const char* tag, const char* text)
{
    if (logger == NULL || !logger->initialized || logger->configuration.log_sender.send == NULL)
    {
        return;
    }

    logger->configuration.log_sender.send(
        logger->configuration.log_sender.context,
        message_type,
        tag == NULL ? default_log_tag : tag,
        text == NULL ? "" : text);
}


bool logger_init(logger_t* logger, const logger_config_t* configuration)
{
    if (logger == NULL || configuration == NULL || configuration->log_sender.send == NULL)
    {
        return false;
    }

    logger->configuration = *configuration;
    logger->initialized = true;
    return true;
}

void logger_log(logger_t* logger, const char* tag, const char* text)
{
    send(logger, LOG_MESSAGE_TYPE_LOG, tag, text);
}

void logger_warning(logger_t* logger, const char* tag, const char* text)
{
    send(logger, LOG_MESSAGE_TYPE_WARNING, tag, text);
}

void logger_error(logger_t* logger, const char* tag, const char* text)
{
    send(logger, LOG_MESSAGE_TYPE_ERROR, tag, text);
}

