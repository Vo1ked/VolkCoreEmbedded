#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum ease_type_t
{
    EASE_LINEAR,
    EASE_SINE_IN,
    EASE_SINE_OUT,
    EASE_SINE_IN_OUT,
    EASE_QUADRATIC_IN,
    EASE_QUADRATIC_OUT,
    EASE_QUADRATIC_IN_OUT,
    EASE_CUBIC_IN,
    EASE_CUBIC_OUT,
    EASE_CUBIC_IN_OUT
} ease_type_t;

typedef struct ease_t ease_t;

typedef struct ease_methods_t
{
    double (*get_value)(const ease_t* ease, double input, ease_type_t type);
} ease_methods_t;

struct ease_t
{
    const ease_methods_t* methods;
};

bool ease_init(ease_t* ease);
double ease_get_value(const ease_t* ease, double input, ease_type_t type);

#ifdef __cplusplus
}
#endif
