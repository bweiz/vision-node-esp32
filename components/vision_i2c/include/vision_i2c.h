#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

typedef struct {
    i2c_master_bus_handle_t bus;
    int sda_gpio;
    int scl_gpio;
    uint32_t freq_hz;
} vision_i2c_bus_t;

typedef struct {
    i2c_master_dev_handle_t dev;
    uint8_t addr_7bit;
} vision_i2c_device_t;

esp_err_t vision_i2c_bus_init(vision_i2c_bus_t *bus,
                              int sda_gpio,
                              int scl_gpio,
                              uint32_t freq_hz);

esp_err_t vision_i2c_add_device(const vision_i2c_bus_t *bus,
                                vision_i2c_device_t *device,
                                uint8_t addr_7bit);

esp_err_t vision_i2c_probe(const vision_i2c_device_t *device,
                           int timeout_ms);

esp_err_t vision_i2c_write(const vision_i2c_device_t *device,
                           const uint8_t *data,
                           size_t len,
                           int timeout_ms);

esp_err_t vision_i2c_read(const vision_i2c_device_t *device,
                          uint8_t *data,
                          size_t len,
                          int timeout_ms);

esp_err_t vision_i2c_write_read(const vision_i2c_device_t *device,
                                const uint8_t *write_data,
                                size_t write_len,
                                uint8_t *read_data,
                                size_t read_len,
                                int timeout_ms);

esp_err_t vision_i2c_scan(const vision_i2c_bus_t *bus,
                          uint8_t *found_addrs,
                          size_t max_found,
                          size_t *found_count,
                          int timeout_ms);
