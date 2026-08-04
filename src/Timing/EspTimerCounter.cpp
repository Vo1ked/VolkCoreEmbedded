#include <Timing/EspTimerCounter.h>

#include <esp_timer.h>

namespace
{
uint64_t get_esp_timer_time_milliseconds(void* context)
{
    (void)context;
    return static_cast<uint64_t>(esp_timer_get_time()) / 1000ULL;
}
}

extern "C" time_counter_t esp_timer_counter_create(void)
{
    return time_counter_t{
        nullptr,
        get_esp_timer_time_milliseconds
    };
}

uint64_t EspTimerCounter::get_time_milliseconds() const
{
    return get_esp_timer_time_milliseconds(nullptr);
}
