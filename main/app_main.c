#include <stdint.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "app_metrics.h"
#include "board_config.h"
#include "grove_vision.h"
#include "vision_i2c.h"

static const char *TAG = "vision_node";

static void log_found_addrs(const uint8_t *addrs, size_t count)
{
    if (addrs == 0 || count == 0) {
        ESP_LOGW(TAG, "no I2C devices found");
        return;
    }

    for (size_t i = 0; i < count; ++i) {
        ESP_LOGI(TAG, "I2C[%u] = 0x%02x", (unsigned)i, addrs[i]);
    }
}

static void debug_i2c_line_state(int sda_gpio, int scl_gpio)
{
    ESP_LOGI(TAG, "---- I2C GPIO line-state diagnostic ----");

    gpio_reset_pin((gpio_num_t)sda_gpio);
    gpio_reset_pin((gpio_num_t)scl_gpio);

    gpio_set_direction((gpio_num_t)sda_gpio, GPIO_MODE_INPUT);
    gpio_set_direction((gpio_num_t)scl_gpio, GPIO_MODE_INPUT);

    // First read: no internal pullups.
    gpio_set_pull_mode((gpio_num_t)sda_gpio, GPIO_FLOATING);
    gpio_set_pull_mode((gpio_num_t)scl_gpio, GPIO_FLOATING);
    vTaskDelay(pdMS_TO_TICKS(20));

    int sda_float = gpio_get_level((gpio_num_t)sda_gpio);
    int scl_float = gpio_get_level((gpio_num_t)scl_gpio);

    ESP_LOGI(TAG, "floating read: SDA(GPIO%d)=%d SCL(GPIO%d)=%d",
             sda_gpio, sda_float, scl_gpio, scl_float);

    // Second read: enable ESP32 internal pullups.
    gpio_set_pull_mode((gpio_num_t)sda_gpio, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode((gpio_num_t)scl_gpio, GPIO_PULLUP_ONLY);
    vTaskDelay(pdMS_TO_TICKS(20));

    int sda_pullup = gpio_get_level((gpio_num_t)sda_gpio);
    int scl_pullup = gpio_get_level((gpio_num_t)scl_gpio);

    ESP_LOGI(TAG, "pullup read:   SDA(GPIO%d)=%d SCL(GPIO%d)=%d",
             sda_gpio, sda_pullup, scl_gpio, scl_pullup);

    ESP_LOGI(TAG, "Expected healthy idle I2C: SDA=1 SCL=1");
    ESP_LOGI(TAG, "----------------------------------------");
}

void app_main(void)
{
    app_metrics_t metrics;
    app_metrics_init(&metrics);

    ESP_LOGI(TAG, "Vision Node ESP32 bring-up starting");
    ESP_LOGI(TAG, "Expected Grove Vision AI V2 addr=0x%02x", BOARD_CONFIG.vision_i2c_addr);

    debug_i2c_line_state(
        BOARD_CONFIG.vision_i2c_sda_gpio,
        BOARD_CONFIG.vision_i2c_scl_gpio
    );

    vision_i2c_bus_t bus;
    esp_err_t err = vision_i2c_bus_init(&bus,
                                        BOARD_CONFIG.vision_i2c_sda_gpio,
                                        BOARD_CONFIG.vision_i2c_scl_gpio,
                                        BOARD_CONFIG.vision_i2c_freq_hz);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C bus init failed, stopping");
        return;
    }

    uint8_t found[16] = {0};
    size_t found_count = 0;
    metrics.i2c_scan_count++;
    ESP_ERROR_CHECK_WITHOUT_ABORT(vision_i2c_scan(&bus, found, 16, &found_count, 50));
    metrics.i2c_devices_found = found_count;
    log_found_addrs(found, found_count);

    grove_vision_t vision;
    err = grove_vision_init_i2c(&vision, &bus, BOARD_CONFIG.vision_i2c_addr);
    if (err != ESP_OK) {
        metrics.vision_probe_fail++;
        app_metrics_log(&metrics);
        return;
    }

    uint16_t avail = 0;
    err = grove_vision_available(&vision, &avail, 100);
    if (err == ESP_OK) {
        metrics.vision_probe_ok++;
        metrics.vision_transport_reads++;
        ESP_LOGI(TAG, "Grove Vision transport responded; available_bytes=%u", avail);
    } else {
        metrics.vision_probe_fail++;
        metrics.vision_transport_errors++;
        ESP_LOGW(TAG, "Grove Vision address was added but transport probe failed: %s", esp_err_to_name(err));
        ESP_LOGW(TAG, "For first debug: check pins, 3.3V/GND, stock firmware, and whether the module is in USB/live-view mode.");
    }

    app_metrics_log(&metrics);

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
