#include <Math/Ease.h>
#include <cmath>

namespace
{
    constexpr double Pi = 3.14159265358979323846;
}

double Ease::GetEase(double input, EaseType curve)
{
    const double normalizedInput = ClampInput(input);

    switch (curve)
    {
        case EaseType::Linear:
            return normalizedInput;

        case EaseType::SineIn:
            return 1.0 - std::cos((normalizedInput * Pi) / 2.0);

        case EaseType::SineOut:
            return std::sin((normalizedInput * Pi) / 2.0);

        case EaseType::SineInOut:
            return -(std::cos(Pi * normalizedInput) - 1.0) / 2.0;

        case EaseType::QuadraticIn:
            return normalizedInput * normalizedInput;

        case EaseType::QuadraticOut:
        {
            const double invertedInput = 1.0 - normalizedInput;
            return 1.0 - (invertedInput * invertedInput);
        }

        case EaseType::QuadraticInOut:
            if (normalizedInput < 0.5)
            {
                return 2.0 * normalizedInput * normalizedInput;
            }
            else
            {
                const double invertedInput = -2.0 * normalizedInput + 2.0;
                return 1.0 - ((invertedInput * invertedInput) / 2.0);
            }

        case EaseType::CubicIn:
            return normalizedInput * normalizedInput * normalizedInput;

        case EaseType::CubicOut:
        {
            const double invertedInput = 1.0 - normalizedInput;
            return 1.0 - (invertedInput * invertedInput * invertedInput);
        }

        case EaseType::CubicInOut:
            if (normalizedInput < 0.5)
            {
                return 4.0 * normalizedInput * normalizedInput * normalizedInput;
            }
            else
            {
                const double invertedInput = -2.0 * normalizedInput + 2.0;
                return 1.0 - ((invertedInput * invertedInput * invertedInput) / 2.0);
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