#include "grove_vision.h"

#include <string.h>
#include "esp_log.h"

static const char *TAG = "grove_vision";
static const uint8_t SSCMA_PREFIX = 0x10;

esp_err_t grove_vision_init_i2c(grove_vision_t *vision,
                                const vision_i2c_bus_t *bus,
                                uint8_t addr_7bit)
{
    if (vision == 0 || bus == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    *vision = (grove_vision_t){0};
    return vision_i2c_add_device(bus, &vision->i2c, addr_7bit);
}

esp_err_t grove_vision_reset_buffer(grove_vision_t *vision,
                                    int timeout_ms)
{
    if (vision == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t cmd[] = {SSCMA_PREFIX, GROVE_VISION_CMD_RESET};
    esp_err_t err = vision_i2c_write(&vision->i2c, cmd, sizeof(cmd), timeout_ms);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "reset buffer failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t grove_vision_available(grove_vision_t *vision,
                                 uint16_t *available_bytes,
                                 int timeout_ms)
{
    if (vision == 0 || available_bytes == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t cmd[] = {SSCMA_PREFIX, GROVE_VISION_CMD_AVAIL};
    uint8_t resp[2] = {0};

    esp_err_t err = vision_i2c_write_read(&vision->i2c,
                                          cmd,
                                          sizeof(cmd),
                                          resp,
                                          sizeof(resp),
                                          timeout_ms);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "available failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Treat response as big-endian length until verified against your module/logic analyzer. */
    *available_bytes = ((uint16_t)resp[0] << 8) | resp[1];
    return ESP_OK;
}

esp_err_t grove_vision_read_raw(grove_vision_t *vision,
                                uint8_t *buf,
                                uint16_t len,
                                int timeout_ms)
{
    if (vision == 0 || buf == 0 || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t cmd[] = {
        SSCMA_PREFIX,
        GROVE_VISION_CMD_READ,
        (uint8_t)(len >> 8),
        (uint8_t)(len & 0xFF),
    };

    return vision_i2c_write_read(&vision->i2c, cmd, sizeof(cmd), buf, len, timeout_ms);
}

esp_err_t grove_vision_write_raw(grove_vision_t *vision,
                                 const uint8_t *buf,
                                 uint16_t len,
                                 int timeout_ms)
{
    if (vision == 0 || buf == 0 || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t header[4] = {
        SSCMA_PREFIX,
        GROVE_VISION_CMD_WRITE,
        (uint8_t)(len >> 8),
        (uint8_t)(len & 0xFF),
    };

    /* Keep the first version intentionally simple: send header, then payload.
       If your module requires header+payload as one transaction, this is one of the first things to fix. */
    esp_err_t err = vision_i2c_write(&vision->i2c, header, sizeof(header), timeout_ms);
    if (err != ESP_OK) {
        return err;
    }

    return vision_i2c_write(&vision->i2c, buf, len, timeout_ms);
}
