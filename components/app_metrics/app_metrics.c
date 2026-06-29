#include "app_metrics.h"
#include "esp_log.h"

static const char *TAG = "metrics";

void app_metrics_init(app_metrics_t *m)
{
    if (m == 0) {
        return;
    }

    *m = (app_metrics_t){0};
    m->boot_count = 1;
}

void app_metrics_log(const app_metrics_t *m)
{
    if (m == 0) {
        return;
    }

    ESP_LOGI(TAG,
             "boot=%lu scans=%lu found=%lu probe_ok=%lu probe_fail=%lu reads=%lu writes=%lu errors=%lu",
             (unsigned long)m->boot_count,
             (unsigned long)m->i2c_scan_count,
             (unsigned long)m->i2c_devices_found,
             (unsigned long)m->vision_probe_ok,
             (unsigned long)m->vision_probe_fail,
             (unsigned long)m->vision_transport_reads,
             (unsigned long)m->vision_transport_writes,
             (unsigned long)m->vision_transport_errors);
}
