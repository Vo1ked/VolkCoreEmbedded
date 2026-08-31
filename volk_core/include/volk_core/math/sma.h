#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct sma_filter_config_t
{
    size_t window_size;
    bool calculate_average_before_window_is_full;
} sma_filter_config_t;

typedef struct sma_filter_t
{
    sma_filter_config_t configuration;
    int *samples;
    int64_t samples_sum;
    size_t next_sample_index;
    size_t samples_count;
    bool initialized;
} sma_filter_t;

bool sma_filter_init(sma_filter_t *filter, const sma_filter_config_t *config);
bool sma_filter_add_sample(sma_filter_t *filter, int sample, int *average);
void sma_filter_reset(sma_filter_t *filter);
void sma_filter_deinit(sma_filter_t *filter);

#ifdef __cplusplus
}
#endif
