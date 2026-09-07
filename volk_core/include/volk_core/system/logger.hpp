#pragma once

#include "volk_core/system/logger.h"

#ifdef __cplusplus

class Logger
{
public:
    explicit Logger(log_sender_t log_sender);

    void log(const char* tag, const char* text);
    void warning(const char* tag, const char* text);
    void error(const char* tag, const char* text);
    bool is_initialized() const;

    logger_t* native_handle();
    const logger_t* native_handle() const;

private:
    logger_t instance{};
};

#endif
