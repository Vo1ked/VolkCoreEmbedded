#include "volk_core/system/logger.h"
#include "volk_core/system/logger.hpp"

namespace
{
constexpr const char* default_log_tag = "logger";

void send(logger_t* logger, log_message_type_t message_type, const char* tag, const char* text)
{
    if (logger == nullptr || !logger->initialized || logger->configuration.log_sender.send == nullptr)
    {
        return;
    }

    logger->configuration.log_sender.send(
        logger->configuration.log_sender.context,
        message_type,
        tag == nullptr ? default_log_tag : tag,
        text == nullptr ? "" : text);
}

const logger_methods_t logger_methods = {
    logger_log,
    logger_warning,
    logger_error
};
}

extern "C" bool logger_init(logger_t* logger, const logger_config_t* configuration)
{
    if (logger == nullptr || configuration == nullptr || configuration->log_sender.send == nullptr)
    {
        return false;
    }

    logger->methods = &logger_methods;
    logger->configuration = *configuration;
    logger->initialized = true;
    return true;
}

extern "C" void logger_log(logger_t* logger, const char* tag, const char* text)
{
    send(logger, LOG_MESSAGE_TYPE_LOG, tag, text);
}

extern "C" void logger_warning(logger_t* logger, const char* tag, const char* text)
{
    send(logger, LOG_MESSAGE_TYPE_WARNING, tag, text);
}

extern "C" void logger_error(logger_t* logger, const char* tag, const char* text)
{
    send(logger, LOG_MESSAGE_TYPE_ERROR, tag, text);
}

Logger::Logger(log_sender_t log_sender)
{
    const logger_config_t configuration = {log_sender};
    logger_init(&instance, &configuration);
}

void Logger::log(const char* tag, const char* text)
{
    logger_log(&instance, tag, text);
}

void Logger::warning(const char* tag, const char* text)
{
    logger_warning(&instance, tag, text);
}

void Logger::error(const char* tag, const char* text)
{
    logger_error(&instance, tag, text);
}

bool Logger::is_initialized() const
{
    return instance.initialized;
}

logger_t* Logger::native_handle()
{
    return &instance;
}

const logger_t* Logger::native_handle() const
{
    return &instance;
}
