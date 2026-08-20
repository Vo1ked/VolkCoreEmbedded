#include "volk_core/math/map.h"
#include "volk_core/math/clamp.h"

static int mad_map(int value, int in_min, int in_max, int out_min, int out_max)
{
    if (in_min == in_max) return out_max;

    value = clamp(value, in_min, in_max);

    return out_min + (value - in_min)*(out_max - out_min) / (in_max - in_min);
}