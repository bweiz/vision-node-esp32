# Learning Notes

## What this repo is really teaching

This is not mainly about AI yet. It is about firmware boundaries:

```text
physical wires
  -> bus driver
  -> transport protocol
  -> raw response bytes
  -> parser
  -> trusted event struct
  -> application behavior
```

## Rules

1. Do not parse before you can log raw bytes.
2. Do not trust a packet until length/checksum/format are checked.
3. Do not control actuators directly from untrusted sensor data.
4. Count errors from day one.
5. Every layer gets a small API.

## Debug log format

Use logs like:

```text
[I2C] addr=0x62 ok
[GVAI] avail=48
[GVAI] raw=7B 22 74 79 ...
[EVENT] class=1 conf=87 box=(10,20,30,40)
[ERR] transport timeout count=3
```

## Mentor question

When your firmware says "person detected", what exact bytes convinced it that this was true?
