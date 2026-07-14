#include <Arduino.h>
#include <Input/ButtonStateMachine/ButtonStateMachine.h>

namespace
{
    constexpr byte ButtonPin = 4;

    void OnStartPress()
    {
        Serial.println("Button start press");
    }

    void OnHold()
    {
        Serial.println("Button hold");
    }

    void OnRelease()
    {
        Serial.println("Button release");
    }

    ButtonStateMachine buttonStateMachine(
        ButtonPin,
        OnStartPress,
        OnHold,
        OnRelease,
        INPUT_PULLUP,
        LOW,
        30,
        500);
}

void setup()
{
    Serial.begin(115200);
    buttonStateMachine.Begin();
}

void loop()
{
    buttonStateMachine.Tick();
}
