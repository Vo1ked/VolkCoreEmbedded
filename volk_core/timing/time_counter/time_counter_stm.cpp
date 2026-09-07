#include "volk_core/timing/time_counter_stm.h"

#include "stm32f4xx_hal.h"

namespace
{
uint64_t get_stm_tick_milliseconds(void* context)
{
    time_counter_stm_context_t* counter_context = static_cast<time_counter_stm_context_t*>(context);
    if (counter_context == nullptr)
    {
        return 0U;
    }

    const uint32_t current_tick_milliseconds = HAL_GetTick();
    if (!counter_context->initialized)
    {
        counter_context->previous_tick_milliseconds = current_tick_milliseconds;
        counter_context->elapsed_milliseconds = current_tick_milliseconds;
        counter_context->initialized = true;
        return counter_context->elapsed_milliseconds;
    }

    counter_context->elapsed_milliseconds +=
        static_cast<uint32_t>(current_tick_milliseconds - counter_context->previous_tick_milliseconds);
    counter_context->previous_tick_milliseconds = current_tick_milliseconds;
    return counter_context->elapsed_milliseconds;
}
}

extern "C" void time_counter_stm_context_init(time_counter_stm_context_t* context)
{
    if (context == nullptr)
    {
        return;
    }

    context->previous_tick_milliseconds = 0U;
    context->elapsed_milliseconds = 0U;
    context->initialized = false;
}

extern "C" time_counter_t time_counter_stm_create(time_counter_stm_context_t* context)
{
    if (context == nullptr)
    {
        return time_counter_t{nullptr, nullptr};
    }

    time_counter_stm_context_init(context);
    return time_counter_t{context, get_stm_tick_milliseconds};
}

uint64_t time_counter_stm::get_time_milliseconds() const
{
    return get_stm_tick_milliseconds(&context);
}
