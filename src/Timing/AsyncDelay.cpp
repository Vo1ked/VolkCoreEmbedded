#include <Timing/AsyncDelay.h>

AsyncDelay::AsyncDelay(bool enableLogs) : EnableLogs(enableLogs)
{
    _subscriptionsCount = 0;
}

bool AsyncDelay::Once(unsigned long delayMilliseconds, Callback callback, const char* name)
{
    return Subscribe(delayMilliseconds, callback, false, name);
}

bool AsyncDelay::Every(unsigned long delayMilliseconds, Callback callback, const char* name)
{
    return Subscribe(delayMilliseconds, callback, true, name);
}

void AsyncDelay::Unsubscribe(Callback callback)
{
    for (byte i = 0; i < _subscriptionsCount; i++)
    {
        if (_subscriptions[i].callback == callback)
        {
            char message[64];
            snprintf(message,sizeof(message),"Removing subscrption %s",_subscriptions[i].name);
            SendLogs(message);
            RemoveAt(i);
            i--;
        }
    }
}

void AsyncDelay::Tick()
{
    unsigned long currentTimeMilliseconds = millis();

    for (byte i = 0; i < _subscriptionsCount; i++)
    {
        Subscription& subscription = _subscriptions[i];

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

bool AsyncDelay::Subscribe(unsigned long delayMilliseconds, Callback callback, bool isRepeat,const char* name)
{
    char message[128];
    char callbackName[64];
    if (!name)
        snprintf(callbackName, sizeof(callbackName), "%s #%u", DEFAULT_NAME, _subscriptionsCount);
    else
        snprintf(callbackName, sizeof(callbackName),"%s", name);
    
    
    if (callback == nullptr)
    {
        Serial.print("No callback subscribe for "); Serial.print(callbackName); Serial.println(" canceled!"); 
        return false;
    }

    if (_subscriptionsCount >= MAX_SUBSCRIPTIONS_COUNT)
    {
        snprintf(message,sizeof(message),"Subcription max count reached! subscrabtion for : %s",callbackName);
        return false;
    }

    _subscriptions[_subscriptionsCount].delayMilliseconds = delayMilliseconds;
    _subscriptions[_subscriptionsCount].startTimeMilliseconds = millis();
    _subscriptions[_subscriptionsCount].callback = callback;
    _subscriptions[_subscriptionsCount].isRepeat = isRepeat;
    snprintf(_subscriptions[_subscriptionsCount].name,sizeof(_subscriptions[_subscriptionsCount].name),"%s",callbackName);
    snprintf(message,sizeof(message),"Subscription %s sucsses at index %d, started at %lu ms,  will be repited %s after %d seconds"
    ,callbackName, _subscriptionsCount,_subscriptions[_subscriptionsCount].startTimeMilliseconds, isRepeat ? "multiple times" : "once",_subscriptions[_subscriptionsCount].delayMilliseconds);
    SendLogs(message);
    _subscriptionsCount++;
    return true;
}

void AsyncDelay::RemoveAt(byte index)
{
    if (index >= _subscriptionsCount)
    {
        char message[64];  
        snprintf(message,sizeof(message),"Out of range ! try get %d but total count is %d", index, _subscriptionsCount);
        SendLogs(message);
        return;
    }

    for (byte i = index; i < _subscriptionsCount - 1; i++)
    {
        _subscriptions[i] = _subscriptions[i + 1];
    }

    _subscriptionsCount--;
}

void AsyncDelay::SendLogs(char* message){
    if (this->EnableLogs)
    {
        Serial.println(message);
    }
    
}