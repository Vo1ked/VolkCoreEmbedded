#include <Timing/AsyncDelay.h>

AsyncDelay::AsyncDelay(bool enableLogs) : EnableLogs(enableLogs)
{
    _subscriptionsCount = 0;
}

unsigned long AsyncDelay::Once(unsigned long delayMilliseconds, Subscription subscription, const char* name)
{
    return Subscribe(delayMilliseconds, subscription, false, name);
}

unsigned long AsyncDelay::Every(unsigned long delayMilliseconds, Subscription subscription, const char* name)
{
    return Subscribe(delayMilliseconds, subscription, true, name);
}

void AsyncDelay::Unsubscribe(unsigned long subscriptionId)
{
    for (byte i = 0; i < _subscriptionsCount; i++)
    {
        if (_subscriptions[i].subscriptionId == subscriptionId)
        {
            char message[64];
            snprintf(message,sizeof(message),"Removing subscrption %s",_subscriptions[i].name);
            SendLogs(message);
            RemoveAt(i);
            return;
        }
    }
}


void AsyncDelay::Tick()
{
    const unsigned long currentTimeMilliseconds = millis();

    unsigned long readySubscriptionIds[MAX_SUBSCRIPTIONS_COUNT];
    byte readySubscriptionsCount = 0;

    // Зберігаємо ID підписок, готових до виконання.
    for (byte i = 0; i < _subscriptionsCount; i++)
    {
        const _subscription& subscription = _subscriptions[i];

        const bool isDelayFinished =
            currentTimeMilliseconds - subscription.startTimeMilliseconds >=
            subscription.delayMilliseconds;

        if (isDelayFinished)
        {
            readySubscriptionIds[readySubscriptionsCount] =
                subscription.subscriptionId;

            readySubscriptionsCount++;
        }
    }

    // Обробляємо за ID, тому зміщення елементів масиву безпечне.
    for (byte i = 0; i < readySubscriptionsCount; i++)
    {
        const unsigned long subscriptionId = readySubscriptionIds[i];

        byte subscriptionIndex = 0;
        bool isSubscriptionFound = false;

        for (byte j = 0; j < _subscriptionsCount; j++)
        {
            if (_subscriptions[j].subscriptionId == subscriptionId)
            {
                subscriptionIndex = j;
                isSubscriptionFound = true;
                break;
            }
        }

        // Попередній callback міг уже видалити цю підписку.
        if (!isSubscriptionFound)
        {
            continue;
        }

        _subscription& subscription =
            _subscriptions[subscriptionIndex];

        const Callback callback =
            subscription.subscription.callback;

        void* context =
            subscription.subscription.context;

        const bool isRepeat = subscription.isRepeat;

        if (isRepeat)
        {
            // Оновлюємо перед callback, бо він може видалити підписку.
            subscription.startTimeMilliseconds =
                currentTimeMilliseconds;
        }
        else
        {
            char message[96];

            snprintf(
                message,
                sizeof(message),
                "Removing subscription %s",
                subscription.name);

            SendLogs(message);

            // Видаляємо до callback, щоб посилання не стало невалідним.
            RemoveAt(subscriptionIndex);
        }

        callback(context);
    }
}

unsigned long AsyncDelay::Subscribe(unsigned long delayMilliseconds, Subscription subscription, bool isRepeat,const char* name)
{
    char message[128];
    char callbackName[64];
    if (!name)
        snprintf(callbackName, sizeof(callbackName), "%s #%u", DEFAULT_NAME, _subscriptionsCount);
    else
        snprintf(callbackName, sizeof(callbackName),"%s", name);
    

    if (subscription.callback == nullptr )
    {
        Serial.print("No callback subscribe for "); Serial.print(callbackName); Serial.println(" canceled!"); 
        return false;
    }

    if (_subscriptionsCount >= MAX_SUBSCRIPTIONS_COUNT)
    {
        snprintf(message,sizeof(message),"Subcription max count reached! subscrabtion for : %s",callbackName);
        return false;
    }
    _subscriptions[_subscriptionsCount].subscriptionId = ++ _lastSubscriptionId;
    _subscriptions[_subscriptionsCount].delayMilliseconds = delayMilliseconds;
    _subscriptions[_subscriptionsCount].startTimeMilliseconds = millis();
    _subscriptions[_subscriptionsCount].subscription = subscription;
    _subscriptions[_subscriptionsCount].isRepeat = isRepeat;
    snprintf(_subscriptions[_subscriptionsCount].name,sizeof(_subscriptions[_subscriptionsCount].name),"%s",callbackName);
    snprintf(message,sizeof(message),"Subscription %s sucsses at index %d, started at %lu ms,  will be repited %s after %d seconds"
    ,callbackName, _subscriptionsCount,_subscriptions[_subscriptionsCount].startTimeMilliseconds, isRepeat ? "multiple times" : "once",_subscriptions[_subscriptionsCount].delayMilliseconds);
    SendLogs(message);
    _subscriptionsCount++;
    return _lastSubscriptionId;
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

void AsyncDelay::SendLogs(const char* message){
    if (this->EnableLogs)
    {
        Serial.println(message);
    }
    
}