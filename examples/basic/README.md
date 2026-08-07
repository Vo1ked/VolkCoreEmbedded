# Basic ESP-IDF example

This is a standalone ESP-IDF project stored in the library repository. It does not link to `VolkCoreEmbedded`.

## Build and run

```bash
cd examples/basic
idf.py set-target esp32s3
idf.py build
idf.py -p COM_PORT flash monitor
```

Replace `COM_PORT` with the serial port used by the board.
