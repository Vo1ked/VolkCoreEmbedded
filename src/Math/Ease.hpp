#pragma once

#include "volk_core/ease.h"

class Ease final
{
public:
    static double Get(double input, VolkCoreEaseType curve);

private:
    Ease() = delete;

    static double ClampInput(double input);
};

