#pragma once

#include <stdint.h>

struct ButtonLocalData
{
public:
    int total_click_count = 0;
    uint64_t last_click_start_milliseconds = 0U;
};
