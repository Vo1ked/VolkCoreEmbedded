#include "Math/Ease.hpp"

#include <cmath>

namespace
{
    constexpr double Pi = 3.14159265358979323846;
}

double Ease::Get(double input, VolkCoreEaseType curve)
{
    const double normalizedInput = ClampInput(input);

    switch (curve)
    {
        case VOLK_CORE_EASE_LINEAR:
            return normalizedInput;

        case VOLK_CORE_EASE_SINE_IN:
            return 1.0 -
                std::cos((normalizedInput * Pi) / 2.0);

        case VOLK_CORE_EASE_SINE_OUT:
            return std::sin((normalizedInput * Pi) / 2.0);

        case VOLK_CORE_EASE_SINE_IN_OUT:
            return -(
                std::cos(Pi * normalizedInput) - 1.0
            ) / 2.0;

        case VOLK_CORE_EASE_QUADRATIC_IN:
            return normalizedInput * normalizedInput;

        case VOLK_CORE_EASE_QUADRATIC_OUT:
        {
            const double invertedInput = 1.0 - normalizedInput;
            return 1.0 - (invertedInput * invertedInput);
        }

        case VOLK_CORE_EASE_QUADRATIC_IN_OUT:
            if (normalizedInput < 0.5)
            {
                return 2.0 *
                    normalizedInput *
                    normalizedInput;
            }
            else
            {
                const double invertedInput =
                    -2.0 * normalizedInput + 2.0;
                return 1.0 -
                    (
                        invertedInput *
                        invertedInput
                    ) / 2.0;
            }

        case VOLK_CORE_EASE_CUBIC_IN:
            return
                normalizedInput *
                normalizedInput *
                normalizedInput;

        case VOLK_CORE_EASE_CUBIC_OUT:
        {
            const double invertedInput = 1.0 - normalizedInput;
            return 1.0 -
                (
                    invertedInput *
                    invertedInput *
                    invertedInput
                );
        }

        case VOLK_CORE_EASE_CUBIC_IN_OUT:
            if (normalizedInput < 0.5)
            {
                return
                    4.0 *
                    normalizedInput *
                    normalizedInput *
                    normalizedInput;
            }
            else
            {
                const double invertedInput =
                    -2.0 * normalizedInput + 2.0;
                return 1.0 -
                    (
                        invertedInput *
                        invertedInput *
                        invertedInput
                    ) / 2.0;
            }
    }

    return normalizedInput;
}

double Ease::ClampInput(double input)
{
    if (input < 0.0)
    {
        return 0.0;
    }

    if (input > 1.0)
    {
        return 1.0;
    }

    return input;
}

