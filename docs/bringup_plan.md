# Bring-up Plan

## Phase 0 — Known-good physical setup

- [ ] Camera ribbon seated correctly
- [ ] Grove cable connected correctly
- [ ] VCC is 3.3 V
- [ ] GND common between ESP32 and Grove module
- [ ] SDA/SCL pins verified for your exact board
- [ ] Module has stock/SenseCraft-compatible firmware

## Phase 1 — I2C scan

Goal: see `0x62`.

Pass:

```text
I2C device found at 0x62
```

Fail cases:

- no devices: wiring, power, wrong pins, missing pullups, module not running
- different address: firmware/mode mismatch, wrong target
- intermittent address: poor connection or clock too fast

## Phase 2 — Transport probe

Goal: use the low-level SSCMA transport commands.

Start with:

```text
AVAIL: 0x10 0x03
RESET: 0x10 0x06
```

Then verify with a logic analyzer if possible.

## Phase 3 — Raw message bridge

Goal: send a simple AT command over the transport and read raw bytes back.

Do not parse semantics yet. Log raw bytes first.

## Phase 4 — Meaningful event struct

Only after raw messages are understood, create:

```c
typedef struct {
    uint32_t timestamp_ms;
    uint16_t class_id;
    uint8_t confidence;
    int16_t x;
    int16_t y;
    int16_t w;
    int16_t h;
} vision_event_t;
```

## Phase 5 — System behavior

Turn vision events into commands for the STM32/fan controller later.
