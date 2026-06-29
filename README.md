# Vision Node ESP32

Clean ESP-IDF firmware starter for an ESP32 host talking to a Grove Vision AI V2 camera module.

This repo is intentionally **firmware-first**:

- no Arduino application layer by default
- explicit board config
- explicit I2C transport layer
- explicit Grove Vision transport layer
- metrics from day one
- TODOs left in places where the real hardware/protocol must be verified

## First milestone

Prove the ESP32 can see the Grove Vision AI V2 over I2C.

Expected first success log:

```text
I2C[0] = 0x62
Grove Vision transport responded; available_bytes=...
```

## Hardware assumptions

- ESP32-S3 target by default
- Grove Vision AI V2 on 3.3 V logic
- I2C transport first
- Expected 7-bit I2C address: `0x62`

Verify your exact SDA/SCL pins. The defaults in `sdkconfig.defaults` are placeholders until you confirm your board wiring.

## Build

```bash
idf.py set-target esp32s3
idf.py menuconfig
idf.py build
idf.py flash monitor
```

In `menuconfig`, check:

```text
Vision Node Config
  Grove Vision I2C SDA GPIO
  Grove Vision I2C SCL GPIO
  Grove Vision I2C bus frequency
  Expected Grove Vision AI V2 I2C address
```

Start at 100 kHz. Move to 400 kHz only after the bus is reliable.

## Repo layout

```text
main/
  app_main.c

components/
  board_config/      compile-time board wiring/config
  vision_i2c/        ESP-IDF I2C master wrapper
  grove_vision/      Grove Vision AI V2 transport wrapper
  app_metrics/       counters/logging

docs/
  bringup_plan.md
  learning_notes.md

tools/
  logic_analyzer_notes.md

tests/
  host/
```

## What is intentionally not done yet

- no inference parser yet
- no object/person event struct yet
- no STM32 fan protocol yet
- no RTOS task split yet
- no custom model work yet

The goal is to build the firmware in layers and understand each layer before hiding it behind a library.

## First engineering question

Where does raw device data first become trusted meaning?

For v0, the answer should be: nowhere yet. v0 only proves transport exists.
