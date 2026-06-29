#pragma once

#include <stdint.h>
#include "sdkconfig.h"

typedef struct {
    int vision_i2c_sda_gpio;
    int vision_i2c_scl_gpio;
    uint32_t vision_i2c_freq_hz;
    uint8_t vision_i2c_addr;
} board_config_t;

extern const board_config_t BOARD_CONFIG;
