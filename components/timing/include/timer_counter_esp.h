#pragma once

#include "time_counter.h"

#ifdef __cplusplus
extern "C"
{
#endif

time_counter_t timer_counter_esp_create(void);

#ifdef __cplusplus
}

class timer_counter_esp final : public timer_counter
{
public:
    timer_counter_esp() = default;
    ~timer_counter_esp() override = default;

    uint64_t get_time_milliseconds() const override;
};
#endif
