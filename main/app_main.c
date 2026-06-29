#include <stdio.h>

#include "esp_log.h"
#include "esp_err.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"

#define TAG "i2c_probe"

// XIAO ESP32S3:
// D4 = GPIO5 = SDA
// D5 = GPIO6 = SCL
#define I2C_SDA_GPIO      5
#define I2C_SCL_GPIO      6
#define I2C_FREQ_HZ       100000
#define GROVE_AI_ADDR     0x62

static void read_i2c_idle_lines(void)
{
    gpio_reset_pin(I2C_SDA_GPIO);
    gpio_reset_pin(I2C_SCL_GPIO);

    gpio_set_direction(I2C_SDA_GPIO, GPIO_MODE_INPUT);
    gpio_set_direction(I2C_SCL_GPIO, GPIO_MODE_INPUT);

    gpio_set_pull_mode(I2C_SDA_GPIO, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(I2C_SCL_GPIO, GPIO_PULLUP_ONLY);

    vTaskDelay(pdMS_TO_TICKS(20));

    int sda = gpio_get_level(I2C_SDA_GPIO);
    int scl = gpio_get_level(I2C_SCL_GPIO);

    ESP_LOGI(TAG, "idle lines: SDA(GPIO%d)=%d SCL(GPIO%d)=%d",
             I2C_SDA_GPIO, sda, I2C_SCL_GPIO, scl);

    if (sda != 1 || scl != 1) {
        ESP_LOGW(TAG, "I2C idle should be SDA=1 SCL=1");
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "minimal I2C probe starting");
    ESP_LOGI(TAG, "SDA=GPIO%d SCL=GPIO%d addr=0x%02X",
             I2C_SDA_GPIO, I2C_SCL_GPIO, GROVE_AI_ADDR);

    // Give the Grove module time to boot.
    vTaskDelay(pdMS_TO_TICKS(3000));

    read_i2c_idle_lines();

    i2c_master_bus_handle_t bus_handle = NULL;

    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &bus_handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_new_master_bus failed: %s", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "probing address 0x%02X...", GROVE_AI_ADDR);

    err = i2c_master_probe(bus_handle, GROVE_AI_ADDR, 1000);

    ESP_LOGI(TAG, "probe result: %s", esp_err_to_name(err));

    if (err == ESP_OK) {
        ESP_LOGI(TAG, "SUCCESS: device ACKed at 0x%02X", GROVE_AI_ADDR);
    } else if (err == ESP_ERR_NOT_FOUND) {
        ESP_LOGW(TAG, "NACK: bus works, but no device answered at 0x%02X", GROVE_AI_ADDR);
    } else if (err == ESP_ERR_TIMEOUT) {
        ESP_LOGE(TAG, "TIMEOUT: bus transaction could not complete");
        ESP_LOGE(TAG, "Likely electrical: stuck line, power, pullups, wiring, or module state");
    } else {
        ESP_LOGE(TAG, "unexpected probe error: %s", esp_err_to_name(err));
    }

    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
