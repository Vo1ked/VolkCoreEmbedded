# Basic ESP-IDF example

This standalone ESP-IDF project connects the component collection from this repository and demonstrates the C API of every module.

## Example pin assignment

| Feature | ESP32-S3 pin |
| --- | --- |
| Blink output | GPIO2 |
| Button input | GPIO4 |
| ADC input for calibration and LDR | GPIO10 / ADC1 channel 9 |
| PWM output | GPIO11 |
| Generic `gpio_volk` output | GPIO12 |

Adjust the pins before flashing if your board uses them for other hardware.

## Build and run

```bash
cd examples/basic
idf.py set-target esp32s3
idf.py build
idf.py -p COM_PORT flash monitor
```

Replace `COM_PORT` with the serial port used by the board.
