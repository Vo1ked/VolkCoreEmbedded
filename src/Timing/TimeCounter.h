#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef uint64_t (*time_counter_get_time_milliseconds_callback_t)(void* context);

typedef struct time_counter_t
{
    void* context;
    time_counter_get_time_milliseconds_callback_t get_time_milliseconds;
} time_counter_t;

#ifdef __cplusplus
}

class TimeCounter
{
public:
    virtual ~TimeCounter() = default;
    virtual uint64_t get_time_milliseconds() const = 0;
};
#endif
