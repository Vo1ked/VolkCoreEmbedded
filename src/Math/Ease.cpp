#include <Math/Ease.h>
#include <cmath>

namespace
{
    constexpr double s_pi = 3.14159265358979323846;
}

double Ease::get_ease(double input, EaseType curve)
{
    const double normalized_input = clamp_input(input);

    switch (curve)
    {
        case EaseType::Linear:
            return normalized_input;

        case EaseType::SineIn:
            return 1.0 - std::cos((normalized_input * s_pi) / 2.0);

        case EaseType::SineOut:
            return std::sin((normalized_input * s_pi) / 2.0);

        case EaseType::SineInOut:
            return -(std::cos(s_pi * normalized_input) - 1.0) / 2.0;

        case EaseType::QuadraticIn:
            return normalized_input * normalized_input;

        case EaseType::QuadraticOut:
        {
            const double inverted_input = 1.0 - normalized_input;
            return 1.0 - (inverted_input * inverted_input);
        }

        case EaseType::QuadraticInOut:
            if (normalized_input < 0.5)
            {
                return 2.0 * normalized_input * normalized_input;
            }
            else
            {
                const double inverted_input = -2.0 * normalized_input + 2.0;
                return 1.0 - ((inverted_input * inverted_input) / 2.0);
            }

        case EaseType::CubicIn:
            return normalized_input * normalized_input * normalized_input;

        case EaseType::CubicOut:
        {
            const double inverted_input = 1.0 - normalized_input;
            return 1.0 - (inverted_input * inverted_input * inverted_input);
        }

        case EaseType::CubicInOut:
            if (normalized_input < 0.5)
            {
                return 4.0 * normalized_input * normalized_input * normalized_input;
            }
            else
            {
                const double inverted_input = -2.0 * normalized_input + 2.0;
                return 1.0 - ((inverted_input * inverted_input * inverted_input) / 2.0);
            }
    }

    return normalized_input;
}

double Ease::clamp_input(double input)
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