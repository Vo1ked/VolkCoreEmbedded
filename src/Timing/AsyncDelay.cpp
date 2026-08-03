#include <Timing/AsyncDelay.h>

AsyncDelay::AsyncDelay(bool enable_logs_arg) : enable_logs(enable_logs_arg)
{
    subscriptions_count = 0;
}

unsigned long AsyncDelay::once(unsigned long delay_milliseconds, Subscription subscription, const char* name)
{
    return subscribe(delay_milliseconds, subscription, false, name);
}

unsigned long AsyncDelay::every(unsigned long delay_milliseconds, Subscription subscription, const char* name)
{
    return subscribe(delay_milliseconds, subscription, true, name);
}

void AsyncDelay::unsubscribe(unsigned long subscription_id)
{
    for (byte i = 0; i < subscriptions_count; i++)
    {
        if (subscriptions[i].subscription_id == subscription_id)
        {
            char message[64];
            snprintf(message,sizeof(message),"Removing subscrption %s",subscriptions[i].name);
            send_logs(message);
            remove_at(i);
            return;
        }
    }
}


void AsyncDelay::tick()
{
    const unsigned long current_time_milliseconds = millis();

    unsigned long ready_subscription_ids[max_subscriptions_count];
    byte ready_subscriptions_count = 0;

    // Зберігаємо ID підписок, готових до виконання.
    for (byte i = 0; i < subscriptions_count; i++)
    {
        const AsyncDelaySubscription& subscription = subscriptions[i];

        const bool is_delay_finished =
            current_time_milliseconds - subscription.start_time_milliseconds >=
            subscription.delay_milliseconds;

        if (is_delay_finished)
        {
            ready_subscription_ids[ready_subscriptions_count] =
                subscription.subscription_id;

            ready_subscriptions_count++;
        }
    }

    // Обробляємо за ID, тому зміщення елементів масиву безпечне.
    for (byte i = 0; i < ready_subscriptions_count; i++)
    {
        const unsigned long subscription_id = ready_subscription_ids[i];

        byte subscription_index = 0;
        bool is_subscription_found = false;

        for (byte j = 0; j < subscriptions_count; j++)
        {
            if (subscriptions[j].subscription_id == subscription_id)
            {
                subscription_index = j;
                is_subscription_found = true;
                break;
            }
        }

        // Попередній callback міг уже видалити цю підписку.
        if (!is_subscription_found)
        {
            continue;
        }

        AsyncDelaySubscription& subscription =
            subscriptions[subscription_index];

        const Callback callback =
            subscription.subscription.callback;

        void* context =
            subscription.subscription.context;

        const bool is_repeat = subscription.is_repeat;

        if (is_repeat)
        {
            // Оновлюємо перед callback, бо він може видалити підписку.
            subscription.start_time_milliseconds =
                current_time_milliseconds;
        }
        else
        {
            char message[96];

            snprintf(
                message,
                sizeof(message),
                "Removing subscription %s",
                subscription.name);

            send_logs(message);

            // Видаляємо до callback, щоб посилання не стало невалідним.
            remove_at(subscription_index);
        }

        callback(context);
    }
}

unsigned long AsyncDelay::subscribe(unsigned long delay_milliseconds, Subscription subscription, bool is_repeat,const char* name)
{
    char message[128];
    char callback_name[64];
    if (!name)
        snprintf(callback_name, sizeof(callback_name), "%s #%u", default_name, subscriptions_count);
    else
        snprintf(callback_name, sizeof(callback_name),"%s", name);
    

    if (subscription.callback == nullptr )
    {
        Serial.print("No callback subscribe for "); Serial.print(callback_name); Serial.println(" canceled!"); 
        return false;
    }

    if (subscriptions_count >= max_subscriptions_count)
    {
        snprintf(message,sizeof(message),"Subcription max count reached! subscrabtion for : %s",callback_name);
        return false;
    }
    subscriptions[subscriptions_count].subscription_id = ++ last_subscription_id;
    subscriptions[subscriptions_count].delay_milliseconds = delay_milliseconds;
    subscriptions[subscriptions_count].start_time_milliseconds = millis();
    subscriptions[subscriptions_count].subscription = subscription;
    subscriptions[subscriptions_count].is_repeat = is_repeat;
    snprintf(subscriptions[subscriptions_count].name,sizeof(subscriptions[subscriptions_count].name),"%s",callback_name);
    snprintf(message,sizeof(message),"Subscription %s sucsses at index %d, started at %lu ms,  will be repited %s after %d seconds"
    ,callback_name, subscriptions_count,subscriptions[subscriptions_count].start_time_milliseconds, is_repeat ? "multiple times" : "once",subscriptions[subscriptions_count].delay_milliseconds);
    send_logs(message);
    subscriptions_count++;
    return last_subscription_id;
}

void AsyncDelay::remove_at(byte index)
{
    if (index >= subscriptions_count)
    {
        char message[64];  
        snprintf(message,sizeof(message),"Out of range ! try get %d but total count is %d", index, subscriptions_count);
        send_logs(message);
        return;
    }

    for (byte i = index; i < subscriptions_count - 1; i++)
    {
        subscriptions[i] = subscriptions[i + 1];
    }

    subscriptions_count--;
}

void AsyncDelay::send_logs(const char* message){
    if (this->enable_logs)
    {
        Serial.println(message);
    }
    
}