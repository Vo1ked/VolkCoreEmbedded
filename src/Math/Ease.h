#pragma once

enum class EaseType
{
    Linear,
    SineIn,
    SineOut,
    SineInOut,
    QuadraticIn,
    QuadraticOut,
    QuadraticInOut,
    CubicIn,
    CubicOut,
    CubicInOut
};

class Ease final
{
public:
    static double get_ease(double input, EaseType curve);

private:
    Ease() = delete;

    static double clamp_input(double input);
};
