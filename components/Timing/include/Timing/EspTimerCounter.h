#pragma once

#include <Timing/TimeCounter.h>

#ifdef __cplusplus
extern "C"
{
#endif

time_counter_t esp_timer_counter_create(void);

#ifdef __cplusplus
}

class EspTimerCounter final : public TimeCounter
{
public:
    EspTimerCounter() = default;
    ~EspTimerCounter() override = default;

    uint64_t get_time_milliseconds() const override;
};
#endif
