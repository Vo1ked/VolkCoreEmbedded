#pragma once

using Callback = void (*)(void* context);
struct Subscription
{
    public:
    Callback callback = nullptr;
    void* context = nullptr;
};
