#pragma once

#include <stdint.h>

typedef struct {
    uint32_t boot_count;
    uint32_t i2c_scan_count;
    uint32_t i2c_devices_found;
    uint32_t vision_probe_ok;
    uint32_t vision_probe_fail;
    uint32_t vision_transport_reads;
    uint32_t vision_transport_writes;
    uint32_t vision_transport_errors;
} app_metrics_t;

void app_metrics_init(app_metrics_t *m);
void app_metrics_log(const app_metrics_t *m);
