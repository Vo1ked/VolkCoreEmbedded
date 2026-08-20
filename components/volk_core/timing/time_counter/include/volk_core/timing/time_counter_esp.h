#pragma once

#include "volk_core/timing/time_counter.h"

#ifdef __cplusplus
extern "C"
{
#endif

time_counter_t time_counter_esp_create(void);

#ifdef __cplusplus
}

class time_counter_esp final : public time_counter
{
public:
    time_counter_esp() = default;
    ~time_counter_esp() override = default;

    uint64_t get_time_milliseconds() const override;
};
#endif
