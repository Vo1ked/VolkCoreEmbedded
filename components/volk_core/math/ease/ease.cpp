#include "volk_core/math/ease.h"

#include <cmath>

namespace
{
constexpr double pi = 3.14159265358979323846;

double clamp_input(double input)
{
    if (input < 0.0) {
        return 0.0;
    }

    if (input > 1.0) {
        return 1.0;
    }

    return input;
}

const ease_methods_t ease_methods = {
    ease_get_value
};
}

extern "C" bool ease_init(ease_t* ease)
{
    if (ease == nullptr)
    {
        return false;
    }

    ease->methods = &ease_methods;
    return true;
}

extern "C" double ease_get_value(const ease_t* ease, double input, ease_type_t type)
{
    if (ease == nullptr || ease->methods == nullptr)
    {
        return 0.0;
    }

    const double normalized_input = clamp_input(input);

    switch (type)
    {
        case EASE_LINEAR:
            return normalized_input;

        case EASE_SINE_IN:
            return 1.0 - std::cos((normalized_input * pi) / 2.0);

        case EASE_SINE_OUT:
            return std::sin((normalized_input * pi) / 2.0);

        case EASE_SINE_IN_OUT:
            return -(std::cos(pi * normalized_input) - 1.0) / 2.0;

        case EASE_QUADRATIC_IN:
            return normalized_input * normalized_input;

        case EASE_QUADRATIC_OUT:
        {
            const double inverted_input = 1.0 - normalized_input;
            return 1.0 - (inverted_input * inverted_input);
        }

        case EASE_QUADRATIC_IN_OUT:
        {
            if (normalized_input < 0.5)
            {
                return 2.0 * normalized_input * normalized_input;
            }

            const double inverted_input = -2.0 * normalized_input + 2.0;
            return 1.0 - ((inverted_input * inverted_input) / 2.0);
        }

        case EASE_CUBIC_IN:
            return normalized_input * normalized_input * normalized_input;

        case EASE_CUBIC_OUT:
        {
            const double inverted_input = 1.0 - normalized_input;
            return 1.0 - (inverted_input * inverted_input * inverted_input);
        }

        case EASE_CUBIC_IN_OUT:
        {
            if (normalized_input < 0.5)
            {
                return 4.0 * normalized_input * normalized_input * normalized_input;
            }

            const double inverted_input = -2.0 * normalized_input + 2.0;
            return 1.0 - ((inverted_input * inverted_input * inverted_input) / 2.0);
        }

        default:
            return normalized_input;
    }
}
