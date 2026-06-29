# Logic Analyzer Notes

Capture these signals first:

- SDA
- SCL
- GND reference

Start with 100 kHz I2C.

Things to check:

- address ACK at 0x62
- command bytes leaving ESP32
- whether the module ACKs each byte
- response length
- clock stretching or timing weirdness

Useful first captures:

```text
I2C scan
AVAIL command: 0x10 0x03
RESET command: 0x10 0x06
READ command: 0x10 0x01 len_hi len_lo
WRITE command: 0x10 0x02 len_hi len_lo
```
