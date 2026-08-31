#include "volk_core/math/sma.h"

#include <stdint.h>
#include <stdlib.h>

bool sma_filter_init(sma_filter_t *filter, const sma_filter_config_t *config)
{
    if (filter == NULL || config == NULL || filter->initialized || config->window_size == 0U ||
        config->window_size > SIZE_MAX / sizeof(int)) {
        return false;
    }

    int *samples = calloc(config->window_size, sizeof(int));
    if (samples == NULL) {
        return false;
    }

    filter->configuration = *config;
    filter->samples = samples;
    filter->samples_sum = 0;
    filter->next_sample_index = 0U;
    filter->samples_count = 0U;
    filter->initialized = true;

    return true;
}

bool sma_filter_add_sample(sma_filter_t *filter, int sample, int *average)
{
    if (filter == NULL || average == NULL || !filter->initialized) {
        return false;
    }

    if (filter->samples_count < filter->configuration.window_size) {
        filter->samples_count++;
    } else {
        filter->samples_sum -= filter->samples[filter->next_sample_index];
    }

    filter->samples[filter->next_sample_index] = sample;
    filter->samples_sum += sample;
    filter->next_sample_index = (filter->next_sample_index + 1U) % filter->configuration.window_size;

    bool is_window_full = filter->samples_count == filter->configuration.window_size;
    if (!filter->configuration.calculate_average_before_window_is_full && !is_window_full) {
        return false;
    }

    *average = (int)(filter->samples_sum / (int64_t)filter->samples_count);
    return true;
}

void sma_filter_reset(sma_filter_t *filter)
{
    if (filter == NULL || !filter->initialized) {
        return;
    }

    filter->samples_sum = 0;
    filter->next_sample_index = 0U;
    filter->samples_count = 0U;
}

void sma_filter_deinit(sma_filter_t *filter)
{
    if (filter == NULL) {
        return;
    }

    free(filter->samples);
    *filter = (sma_filter_t){0};
}
