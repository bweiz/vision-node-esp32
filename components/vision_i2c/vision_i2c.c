#include "vision_i2c.h"

#include "esp_log.h"

static const char *TAG = "vision_i2c";

esp_err_t vision_i2c_bus_init(vision_i2c_bus_t *bus,
                              int sda_gpio,
                              int scl_gpio,
                              uint32_t freq_hz)
{
    if (bus == 0 || freq_hz == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    *bus = (vision_i2c_bus_t){0};
    bus->sda_gpio = sda_gpio;
    bus->scl_gpio = scl_gpio;
    bus->freq_hz = freq_hz;

    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = sda_gpio,
        .scl_io_num = scl_gpio,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &bus->bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_new_master_bus failed: %s", esp_err_to_name(err));
        return err;
    }

    ESP_LOGI(TAG, "bus init: SDA=%d SCL=%d freq=%lu", sda_gpio, scl_gpio, (unsigned long)freq_hz);
    return ESP_OK;
}

esp_err_t vision_i2c_add_device(const vision_i2c_bus_t *bus,
                                vision_i2c_device_t *device,
                                uint8_t addr_7bit)
{
    if (bus == 0 || bus->bus == 0 || device == 0 || addr_7bit > 0x7F) {
        return ESP_ERR_INVALID_ARG;
    }

    *device = (vision_i2c_device_t){0};
    device->addr_7bit = addr_7bit;

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = addr_7bit,
        .scl_speed_hz = bus->freq_hz,
    };

    esp_err_t err = i2c_master_bus_add_device(bus->bus, &dev_config, &device->dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "add device 0x%02x failed: %s", addr_7bit, esp_err_to_name(err));
        return err;
    }

    return ESP_OK;
}

esp_err_t vision_i2c_probe(const vision_i2c_device_t *device,
                           int timeout_ms)
{
    if (device == 0 || device->dev == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    /* A zero-length transmit is not guaranteed across all adapters/devices, so send a harmless probe byte only
       when you know the target tolerates it. For now, use a short read of zero bytes by trying transmit_receive
       with no read is not supported. The scan path below is the main probe. */
    const uint8_t cmd[] = {0x10, 0x03}; /* SSCMA transport: AVAIL(to read). */
    uint8_t resp[2] = {0};
    return i2c_master_transmit_receive(device->dev, cmd, sizeof(cmd), resp, sizeof(resp), timeout_ms);
}

esp_err_t vision_i2c_write(const vision_i2c_device_t *device,
                           const uint8_t *data,
                           size_t len,
                           int timeout_ms)
{
    if (device == 0 || device->dev == 0 || data == 0 || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_transmit(device->dev, data, len, timeout_ms);
}

esp_err_t vision_i2c_read(const vision_i2c_device_t *device,
                          uint8_t *data,
                          size_t len,
                          int timeout_ms)
{
    if (device == 0 || device->dev == 0 || data == 0 || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_receive(device->dev, data, len, timeout_ms);
}

esp_err_t vision_i2c_write_read(const vision_i2c_device_t *device,
                                const uint8_t *write_data,
                                size_t write_len,
                                uint8_t *read_data,
                                size_t read_len,
                                int timeout_ms)
{
    if (device == 0 || device->dev == 0 || write_data == 0 || write_len == 0 ||
        read_data == 0 || read_len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    return i2c_master_transmit_receive(device->dev,
                                       write_data,
                                       write_len,
                                       read_data,
                                       read_len,
                                       timeout_ms);
}

esp_err_t vision_i2c_scan(const vision_i2c_bus_t *bus,
                          uint8_t *found_addrs,
                          size_t max_found,
                          size_t *found_count,
                          int timeout_ms)
{
    if (bus == 0 || bus->bus == 0 || found_count == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    *found_count = 0;

    for (uint8_t addr = 0x62; addr <= 0x62; addr++) {
        esp_err_t err = i2c_master_probe(bus->bus, addr, timeout_ms);
        if (err == ESP_OK) {
            ESP_LOGI(TAG, "found I2C device at 0x%02x", addr);
            if (found_addrs != 0 && *found_count < max_found) {
                found_addrs[*found_count] = addr;
            }
            (*found_count)++;
        }
    }

    return ESP_OK;
}
