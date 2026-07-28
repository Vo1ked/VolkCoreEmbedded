#include "volk_core/volk_core.h"

int VolkCore_CHeaderSmoke(void)
{
    VolkCoreButtonConfiguration button_configuration = {0};
    VolkCoreLdrConfiguration ldr_configuration = {0};
    VolkCorePwmOutputConfiguration pwm_configuration = {0};

    return
        (int)button_configuration.pin +
        (int)ldr_configuration.analog_input.pin +
        (int)pwm_configuration.channel;
}

