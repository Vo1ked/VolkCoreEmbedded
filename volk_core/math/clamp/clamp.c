#include "volk_core/math/clamp.h"

static int clamp(int value, int val_min, int val_max)
{
    if (value < val_min) return val_min;
    if (value > val_max) return val_max;
    return value;
}
