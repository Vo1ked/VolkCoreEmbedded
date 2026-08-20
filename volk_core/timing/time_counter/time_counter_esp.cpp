#include "volk_core/timing/time_counter_esp.h"

#include <esp_timer.h>

namespace
{
uint64_t get_esp_timer_milliseconds(void* context)
{
    (void)context;
    return esp_timer_get_time() / 1000UL;
}
}

extern "C" time_counter_t time_counter_esp_create(void)
{
    return time_counter_t{nullptr, get_esp_timer_milliseconds };
}

uint64_t time_counter_esp::get_time_milliseconds() const
{
    return get_esp_timer_milliseconds(nullptr);
}
