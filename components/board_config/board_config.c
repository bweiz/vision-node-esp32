#include "board_config.h"
#include "sdkconfig.h"

const board_config_t BOARD_CONFIG = {
    .vision_i2c_sda_gpio = CONFIG_VISION_I2C_SDA_GPIO,
    .vision_i2c_scl_gpio = CONFIG_VISION_I2C_SCL_GPIO,
    .vision_i2c_freq_hz  = CONFIG_VISION_I2C_FREQ_HZ,
    .vision_i2c_addr     = CONFIG_VISION_I2C_EXPECTED_ADDR,
};
