#pragma once

#include <Input/ButtonStateMachine/ButtonStateMachine.h>

using Callback = void (*)(void* context);
using ValueCallback = void (*)(void* context, float value);
using ButtonEventCallback = void (*)(void* context, ButtonStateMachine& stateMachine);

struct Subscription
{
public:
    void* context = nullptr;
    Callback callback = nullptr;
};

struct ValueSubscription
{
public:
    void* context = nullptr;
    ValueCallback callback = nullptr;
};

struct ButtonSubscription
{
public:
    void* context = nullptr;
    ButtonEventCallback callback = nullptr;
};