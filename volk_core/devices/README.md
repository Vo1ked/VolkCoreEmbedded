# Devices

Modules: `rts_ds1307`, `memory_at24c32e`, `oled_SSD1306`.
SPI module: [`climate_bme280`](climate_bme280/README.md), with nonblocking
forced measurements of temperature, relative humidity and pressure.
It owns its SPI device, uses a borrowed monotonic clock, and returns
`spi_result_t`; `BUSY` means reset/conversion is still pending.
The following notes describe the I2C modules.
Public headers: `volk_core/devices/<module>.h`. Each module is an ESP-IDF
component, while its C implementation depends only on portable `i2c`,
`gpio_volk`, `logger`, and the C standard library. Other build systems can
compile these sources directly with their own adapters.

Zero-initialize all objects. Initialize the bus/logger first, keep their
storage alive, use one owner task, and remove devices before shutting down
the bus. Functions return `i2c_result_t`; check every result. GPIO and delay
contexts are borrowed. A failed EEPROM write may have modified earlier pages.
An OLED init failure can retain an initialized handle if cleanup fails; call
deinit again before retrying. Deinit releases the bus handle; it does not
power off the display. Call set_power(false) first if required.

- DS1307: fixed 7-bit address 0x68, 100 kHz, BCD conversion including 12-hour
  reads, 24-hour writes, CH status, validated Gregorian calendar, SQW/OUT,
  and 56-byte RAM access. init does not change the clock.
  `rts_ds1307_config_t.base_year` selects the inclusive 100-year window;
  zero defaults to 2000. Nonzero values 1..65436 are accepted. For example,
  1970 selects 1970..2069, preserving YY as the last two decimal digits.
  Out-of-window writes are rejected. The fixed window does not track century
  rollovers. Gregorian validation rejects February 29 in 1900/2100; the chip
  itself requires software calendar correction for such century years.
  In the project, set Devices example / RTC first year of the 100-year window
  (`CONFIG_EXAMPLE_RTC_BASE_YEAR`). The opt-in date example uses base_year+26.
- AT24C32E: 0x50..0x57, 4096 bytes, 16-bit word addresses, 32-byte pages.
  Writes split at page boundaries, wait at least 5 ms per page, then probe ACK.
  Optional GPIO WP is high at idle and low only while writing. Without GPIO,
  WP must be physically low for writes. A high external WP can ACK a write
  without storing it; read back to verify.
- SSD1306: I2C 0x3c/0x3d, 128x32 or 128x64, optional GPIO reset, internal
  charge pump or external VCC configuration, page-major framebuffer and
  16-byte data chunks. Initialization sends display OFF, multiplex, offset,
  start line, horizontal addressing, segment remap, COM scan/configuration,
  clock, contrast, precharge, VCOMH, charge pump, RAM/normal display, scroll
  disable, clears RAM, then display ON. Buffer edits require update().

The Module 4.4 project's main/main.c combines the RTC, SSD1306, NTC and
BME280, with independent error states and scheduler-driven retries.
See that project's README for wiring, menuconfig and screen/log output.

Use suitable supplies and I2C pull-ups: DS1307 requires 5 V supply; AT24C32E
requires 1.7..3.6 V. Do not expose ESP32 pins to 5 V pull-ups. Check the actual
module's pull-ups and level shifting before sharing the bus.

Sources:
- https://www.analog.com/media/en/technical-documentation/data-sheets/DS1307.pdf
- https://www.microchip.com/en-us/product/at24c32e
- https://files.waveshare.com/upload/a/af/SSD1306-Revision_1.1.pdf
