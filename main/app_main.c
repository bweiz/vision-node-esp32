#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "esp_log.h"
#include "esp_err.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "portmacro.h"

#define TAG "grove_i2c_smoke"

// XIAO ESP32S3:
// D4 = GPIO5 = SDA
// D5 = GPIO6 = SCL
#define I2C_SDA_GPIO      5
#define I2C_SCL_GPIO      6
#define I2C_FREQ_HZ       100000
#define GROVE_AI_ADDR     0x62

#define I2C_TIMEOUT_MS    1000

// Assumed low-level Grove/SenseCraft transport commands.
#define SSCMA_PREFIX      0x10
#define CMD_READ          0x01
#define CMD_WRITE         0x02
#define CMD_AVAIL         0x03
#define CMD_RESET         0x06



static void dump_ascii(const char *label, const uint8_t *buf, size_t len)
{
    printf("%s (%u bytes):\n", label, (unsigned)len);

    for (size_t i = 0; i < len; i++) {
        char c = (char)buf[i];

        if (c >= 32 && c <= 126) {
            putchar(c);
        } else if (c == '\r') {
            printf("\\r");
        } else if (c == '\n') {
            printf("\\n\n");
        } else {
            putchar('.');
        }
    }

    printf("\n");
}

static void dump_hex(const char *label, const uint8_t *buf, size_t len)
{
    printf("%s (%u bytes):", label, (unsigned)len);

    for (size_t i = 0; i < len; i++) {
        printf(" %02X", buf[i]);
    }

    printf("\n");
}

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

static esp_err_t grove_reset(i2c_master_dev_handle_t dev)
{
    const uint8_t tx[] = {
        SSCMA_PREFIX,
        CMD_RESET,
    };

    //dump_hex("TX reset", tx, sizeof(tx));

    esp_err_t err = i2c_master_transmit(dev, tx, sizeof(tx), I2C_TIMEOUT_MS);

    ESP_LOGI(TAG, "reset result: %s", esp_err_to_name(err));
    return err;
}

static esp_err_t grove_available(i2c_master_dev_handle_t dev, uint16_t *available_out)
{
    if (available_out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t tx[] = {
        SSCMA_PREFIX,
        CMD_AVAIL,
        0x00,
        0x00,
        0x00,
        0x00,
    };

    uint8_t rx[2] = {0};

    //dump_hex("TX avail", tx, sizeof(tx));

    esp_err_t err = i2c_master_transmit(dev, tx, sizeof(tx), I2C_TIMEOUT_MS);
    ESP_LOGI(TAG, "avail command transmit result: %s", esp_err_to_name(err));

    if (err != ESP_OK) {
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(100));

    err = i2c_master_receive(dev, rx, sizeof(rx), I2C_TIMEOUT_MS);
    ESP_LOGI(TAG, "avail receive result: %s", esp_err_to_name(err));

    if (err == ESP_OK) {
        //dump_hex("RX avail", rx, sizeof(rx));
        *available_out = ((uint16_t)rx[0] << 8) | rx[1];

        ESP_LOGI(TAG, "available bytes interpreted as: %u",
                 (unsigned)*available_out);
    }

    return err;
}

static esp_err_t grove_read_raw(i2c_master_dev_handle_t dev,
                                uint8_t *buf,
                                uint16_t len)
{
    if (buf == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    const uint8_t tx[] = {
        SSCMA_PREFIX,
        CMD_READ,
        (uint8_t)(len >> 8),
        (uint8_t)(len & 0xFF),
        0x00,
        0x00,
    };

    //dump_hex("TX read", tx, sizeof(tx));

    esp_err_t err = i2c_master_transmit(dev, tx, sizeof(tx), I2C_TIMEOUT_MS);
    ESP_LOGI(TAG, "read command transmit result: %s", esp_err_to_name(err));

    if (err != ESP_OK) {
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(100));

    err = i2c_master_receive(dev, buf, len, I2C_TIMEOUT_MS);
    ESP_LOGI(TAG, "read receive result: %s", esp_err_to_name(err));

    if (err == ESP_OK) {
        //dump_hex("RX raw", buf, len);
    }

    return err;
}

static esp_err_t grove_write_at(i2c_master_dev_handle_t dev, const char *cmd)
{
    if (cmd == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    size_t cmd_len = strlen(cmd);

    if (cmd_len == 0 || cmd_len > 240) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t tx[256] = {0};

    tx[0] = SSCMA_PREFIX;
    tx[1] = CMD_WRITE;
    tx[2] = (uint8_t)(cmd_len >> 8);
    tx[3] = (uint8_t)(cmd_len & 0xFF);

    memcpy(&tx[4], cmd, cmd_len);

    // Two trailing zeros, matching the transport examples.
    tx[4 + cmd_len] = 0x00;
    tx[5 + cmd_len] = 0x00;

    size_t tx_len = 6 + cmd_len;

    //dump_hex("TX AT write", tx, tx_len);
    ESP_LOGI(TAG, "TX AT text: %s", cmd);

    esp_err_t err = i2c_master_transmit(dev, tx, tx_len, I2C_TIMEOUT_MS);

    ESP_LOGI(TAG, "AT write result: %s", esp_err_to_name(err));
    return err;
}

typedef enum {
    GROVE_MSG_UNKNOWN = 0,
    GROVE_MSG_STAT,
    GROVE_MSG_MODELS,
    GROVE_MSG_INVOKE_CONFIG,
    GROVE_MSG_INFERENCE_RESULT,
    GROVE_MSG_ERROR
} grove_msg_type_t;

static grove_msg_type_t classify_grove_message(const char *line)
{
    if (line == NULL) {
        return GROVE_MSG_UNKNOWN;
    }

    if (strstr(line, "\"code\": 0") == NULL) {
        return GROVE_MSG_ERROR;
    }

    if (strstr(line, "\"name\": \"STAT?\"") != NULL) {
        return GROVE_MSG_STAT;
    }

    if (strstr(line, "\"name\": \"MODELS?\"") != NULL) {
        return GROVE_MSG_MODELS;
    }

    if (strstr(line, "\"name\": \"INVOKE\"") != NULL) {
        if (strstr(line, "\"boxes\"") != NULL &&
            strstr(line, "\"resolution\"") != NULL) {
            return GROVE_MSG_INFERENCE_RESULT;
        }

        if (strstr(line, "\"algorithm\"") != NULL &&
            strstr(line, "\"sensor\"") != NULL) {
            return GROVE_MSG_INVOKE_CONFIG;
        }

        return GROVE_MSG_UNKNOWN;
    }

    return GROVE_MSG_UNKNOWN;
}


static const char *grove_msg_type_name(grove_msg_type_t type)
{
    switch (type) {
        case GROVE_MSG_STAT:
            return "STAT";
        case GROVE_MSG_MODELS:
            return "MODELS";
        case GROVE_MSG_INVOKE_CONFIG:
            return "INVOKE_CONFIG";
        case GROVE_MSG_INFERENCE_RESULT:
            return "INFERENCE_RESULT";
        case GROVE_MSG_ERROR:
            return "ERROR";
        case GROVE_MSG_UNKNOWN:
        default:
            return "UNKNOWN";
    }
}

static void handle_inference_result(const char *line) {
    if (line == NULL) {
        return;
    }

    const char *count_pos = strstr(line, "\"count\":");
    int count = -1;
    if (count_pos != NULL) {
        sscanf(count_pos, "\"count\": %d", &count);
    }

    bool boxes_empty = strstr(line, "\"boxes\": []") != NULL;
    int boxes_count = boxes_empty ? 0 : -1; 
    
    const char *res_pos = strstr(line, "\"resolution\":");
    int width = -1;
    int height = -1;

    if (res_pos != NULL) {
        sscanf(res_pos, "\"resolution\" : [%d, %d]", &width, &height);
    }

    ESP_LOGI(TAG,
             "INFERENCE: count=%d boxes=%d resolution=%dx%d",
             count,
             boxes_count,
             width,
             height);

}


#define STREAM_BUF_SIZE 1024

static uint8_t stream_buf[STREAM_BUF_SIZE];
static size_t stream_len = 0;

static void stream_push_bytes(const uint8_t *data, size_t len) {
    //  Append new bytes to stream_buf
    //  search for \n and treat everything before as message
    //  trim \r if present
    //  Null terminate temporarily to treat as string
    //  Move leftover bytes to front of the buffer
    //  keep incomplete messages for next read

    if (data == NULL || len == 0) {
        return;
    }

    if (len > STREAM_BUF_SIZE) {    
        ESP_LOGW(TAG, "incoming chunk too large");
        return;
    } 

    if (len > STREAM_BUF_SIZE - stream_len) {
        ESP_LOGW(TAG, "stream buffer overflow, dropping buffered data");
        stream_len = 0;
    }


    
    memcpy(&stream_buf[stream_len], data, len);
    stream_len += len;

    while(1) {
        uint8_t *newline = memchr(stream_buf, '\n', stream_len);

        if (newline == NULL) {
            break;
        }

        size_t newline_index = newline - stream_buf;

        stream_buf[newline_index] = '\0';

        char *line = (char *)stream_buf;

        if (line[0] == '\r') {
            line++;
        }
    
        if (line[0] != '\0') {
            grove_msg_type_t type = classify_grove_message(line);

            ESP_LOGI(TAG, "GROVE MSG TYPE: %s", grove_msg_type_name(type));
            ESP_LOGI(TAG, "GROVE MSG: %s", line); 

            if (type == GROVE_MSG_INFERENCE_RESULT) {
                handle_inference_result(line);
            }
        }

        size_t consumed = newline_index + 1;
        size_t remaining = stream_len - consumed;

        memmove(stream_buf, &stream_buf[consumed], remaining);
        stream_len = remaining;
    }


}


void app_main(void)
{
    ESP_LOGI(TAG, "Grove Vision I2C smoke test starting");
    ESP_LOGI(TAG, "SDA=GPIO%d SCL=GPIO%d addr=0x%02X",
             I2C_SDA_GPIO, I2C_SCL_GPIO, GROVE_AI_ADDR);

    // Give the Grove module time to boot.
    vTaskDelay(pdMS_TO_TICKS(3000));

    read_i2c_idle_lines();

    i2c_master_bus_handle_t bus = NULL;

    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .sda_io_num = I2C_SDA_GPIO,
        .scl_io_num = I2C_SCL_GPIO,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &bus);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_new_master_bus failed: %s", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "probing address 0x%02X...", GROVE_AI_ADDR);

    err = i2c_master_probe(bus, GROVE_AI_ADDR, I2C_TIMEOUT_MS);
    ESP_LOGI(TAG, "probe result: %s", esp_err_to_name(err));

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "device did not ACK; stopping here");
        return;
    }

    i2c_master_dev_handle_t dev = NULL;

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = GROVE_AI_ADDR,
        .scl_speed_hz = I2C_FREQ_HZ,
    };

    err = i2c_master_bus_add_device(bus, &dev_config, &dev);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_master_bus_add_device failed: %s", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "device handle created");

    vTaskDelay(pdMS_TO_TICKS(500));

    grove_write_at(dev, "AT+STAT?\r");

    vTaskDelay(pdMS_TO_TICKS(500));

    grove_write_at(dev, "AT+MODELS?\r");

    vTaskDelay(pdMS_TO_TICKS(500));

    // Optional: clear/reset the module buffer.
    //grove_reset(dev);

    //vTaskDelay(pdMS_TO_TICKS(200));

    uint32_t last_invoke_ms = 0;

    while (1) {

        uint32_t now_ms = xTaskGetTickCount() * portTICK_PERIOD_MS;

        if ((now_ms - last_invoke_ms) >= 2000) {
            grove_write_at(dev, "AT+INVOKE=1,0,1\r");
            last_invoke_ms = now_ms;
        }

        uint16_t available = 0;
        esp_err_t err = grove_available(dev, &available);

        if (err == ESP_OK && available > 0) {
            uint16_t to_read = available;

            if (to_read > 256) {
                to_read = 256;
            }

            uint8_t rx[256] = {0};

            err = grove_read_raw(dev, rx, to_read);

            if (err == ESP_OK) {
                stream_push_bytes(rx, to_read);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
