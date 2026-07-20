#pragma once

using Callback = void (*)(void* context);
using ValueCallback = void (*)(void* context, float value);

struct Subscription
{
public:
    Callback callback = nullptr;
    void* context = nullptr;
};

struct ValueSubscription
{
public:
    ValueCallback callback = nullptr;
    void* context = nullptr;
};
