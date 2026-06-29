#pragma once

#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "vision_i2c.h"

typedef struct {
    vision_i2c_device_t i2c;
} grove_vision_t;

/* Low-level SSCMA transport commands documented by Seeed SenseCraft Tool Blocks. */
typedef enum {
    GROVE_VISION_CMD_READ  = 0x01,
    GROVE_VISION_CMD_WRITE = 0x02,
    GROVE_VISION_CMD_AVAIL = 0x03,
    GROVE_VISION_CMD_RESET = 0x06,
} grove_vision_transport_cmd_t;

esp_err_t grove_vision_init_i2c(grove_vision_t *vision,
                                const vision_i2c_bus_t *bus,
                                uint8_t addr_7bit);

esp_err_t grove_vision_reset_buffer(grove_vision_t *vision,
                                    int timeout_ms);

esp_err_t grove_vision_available(grove_vision_t *vision,
                                 uint16_t *available_bytes,
                                 int timeout_ms);

esp_err_t grove_vision_read_raw(grove_vision_t *vision,
                                uint8_t *buf,
                                uint16_t len,
                                int timeout_ms);

esp_err_t grove_vision_write_raw(grove_vision_t *vision,
                                 const uint8_t *buf,
                                 uint16_t len,
                                 int timeout_ms);
