#include "AsyncDelay.h"

AsyncDelay::AsyncDelay(bool enableLogs) : EnableLogs(enableLogs)
{
    subscriptionsCount = 0;
}

bool AsyncDelay::Once(unsigned long delayMilliseconds, Callback callback,const char* name = nullptr)
{
    return Subscribe(delayMilliseconds, callback, false, name);
}

bool AsyncDelay::Every(unsigned long delayMilliseconds, Callback callback,const char* name = nullptr)
{
    return Subscribe(delayMilliseconds, callback, true, name);
}

void AsyncDelay::Unsubscribe(Callback callback)
{
    for (byte i = 0; i < subscriptionsCount; i++)
    {
        if (subscriptions[i].callback == callback)
        {
            char message[64];
            snprintf(message,sizeof(message),"Removing subscrption %s",subscriptions[i].name);
            SendLogs(message);
            RemoveAt(i);
            i--;
        }
    }
}

void AsyncDelay::Tick()
{
    unsigned long currentTimeMilliseconds = millis();

    for (byte i = 0; i < subscriptionsCount; i++)
    {
        Subscription& subscription = subscriptions[i];

        if (currentTimeMilliseconds - subscription.startTimeMilliseconds >= subscription.delayMilliseconds)
        {
            subscription.callback();

            if (subscription.isRepeat)
            {
                subscription.startTimeMilliseconds = currentTimeMilliseconds;
            }
            else
            {
                char message[64];
                snprintf(message,sizeof(message),"Removing subscrption %s",subscription.name);
                SendLogs(message);
                RemoveAt(i);
                i--;
            }
        }
    }
}

bool AsyncDelay::Subscribe(unsigned long delayMilliseconds, Callback callback, bool isRepeat,
    const char* name = nullptr)
{
    char message[128];
    char callbackName[64];
    if (!name)
        snprintf(callbackName, sizeof(callbackName), "%s #%u", DEFAULT_NAME, subscriptionsCount);
    else
        snprintf(callbackName, sizeof(callbackName),"%s", name);
    
    
    if (callback == nullptr)
    {
        Serial.print("No callback subscribe for "); Serial.print(callbackName); Serial.println(" canceled!"); 
        return false;
    }

    if (subscriptionsCount >= MAX_SUBSCRIPTIONS_COUNT)
    {
        snprintf(message,sizeof(message),"Subcription max count reached! subscrabtion for : %s",callbackName);
        return false;
    }

    subscriptions[subscriptionsCount].delayMilliseconds = delayMilliseconds;
    subscriptions[subscriptionsCount].startTimeMilliseconds = millis();
    subscriptions[subscriptionsCount].callback = callback;
    subscriptions[subscriptionsCount].isRepeat = isRepeat;
    snprintf(subscriptions[subscriptionsCount].name,sizeof(subscriptions[subscriptionsCount].name),"%s",callbackName);
    snprintf(message,sizeof(message),"Subscription %s sucsses at index %d, started at %lu ms,  will be repited %s after %d seconds"
    ,callbackName, subscriptionsCount,subscriptions[subscriptionsCount].startTimeMilliseconds, isRepeat ? "multiple times" : "once",subscriptions[subscriptionsCount].delayMilliseconds);
    SendLogs(message);
    subscriptionsCount++;
    return true;
}

void AsyncDelay::RemoveAt(byte index)
{
    if (index >= subscriptionsCount)
    {
        char message[64];  
        snprintf(message,sizeof(message),"Out of range ! try get %d but total count is %d", index, subscriptionsCount));
        SendLogs(message);
        return;
    }

    for (byte i = index; i < subscriptionsCount - 1; i++)
    {
        subscriptions[i] = subscriptions[i + 1];
    }

    subscriptionsCount--;
}

void AsyncDelay::SendLogs(char* message){
    if (this->EnableLogs)
    {
        Serial.println(message);
    }
    
}