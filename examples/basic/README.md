# Basic ESP-IDF example

This standalone ESP-IDF project connects the component collection from this repository and demonstrates the C API of every module.

## Example pin assignment

| Feature | ESP32-S3 pin |
| --- | --- |
| Blink output | GPIO2 |
| Button input | GPIO4 |
| ADC calibration input | GPIO10 / ADC1 channel 9 |
| PWM output | GPIO11 |
| Generic `gpio_volk` output | GPIO12 |

Adjust the pins before flashing if your board uses them for other hardware.

The button uses `button_esp_create()` with a pull-down and an active-high input.
It runs the portable C state machine from `tick()`, reports events through the
existing C callback and writes diagnostics through `logger`. This example selects
`long_press_button_config_create()`. Mutable press data and timing settings travel
between states in a separate `button_state_context_t`. GPIO interrupts queue edges
and notify the owning task; debounce, state callbacks and logging run outside ISR.
The component uses C without dynamic allocation for its state machine or edge queue.
See [the button documentation](../../volk_core/input/button_state_machine/README.md)
for the STM32 adapter and migration from the old C++ implementation.

## Build and run

```bash
cd examples/basic
idf.py set-target esp32s3
idf.py build
idf.py -p COM_PORT flash monitor
```

Replace `COM_PORT` with the serial port used by the board.
