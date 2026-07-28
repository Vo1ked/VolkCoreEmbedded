#pragma once

#include <cstdint>

#include "Timing/AsyncDelay.hpp"
#include "volk_core/callbacks.h"
#include "volk_core/ldr.h"
#include "volk_core/status.h"

class Ldr final
{
public:
    Ldr(
        AsyncDelay& asyncDelay,
        const VolkCoreLdrConfiguration& configuration
    );
    ~Ldr();

    Ldr(const Ldr&) = delete;
    Ldr& operator=(const Ldr&) = delete;

    VolkCoreStatus Initialize();
    VolkCoreStatus Start(VolkCoreValueSubscription onValueChanged);
    void Stop();
    VolkCoreStatus Read(int32_t& outputRawValue);

private:
    static void OnReadTimer(void* context);
    void ReadAndNotify();

    AsyncDelay& _asyncDelay;
    const Platform& _platform;
    VolkCoreLdrConfiguration _configuration;
    VolkCoreValueSubscription _onValueChanged{nullptr, nullptr};
    void* _analogInput = nullptr;
    uint32_t _readSubscriptionId = 0;
};

