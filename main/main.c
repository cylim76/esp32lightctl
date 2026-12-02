#include "esp_check.h"
#include "esp_log.h"
#include "esp_system.h"
#include "diagnostics.h"
#include "storage_manager.h"
#include "backup_restore.h"
#include "stage_config.h"
#if LIGHTGW_HAS_CONTROL
#include "device_control.h"
#endif
#include "extension_manager.h"
#if LIGHTGW_HAS_IR
#include "ir_manager.h"
#endif
#if LIGHTGW_HAS_RF433
#include "rf433_manager.h"
#endif
#if LIGHTGW_HAS_SCHEDULER
#include "scheduler.h"
#endif
#include "settings.h"
#include "time_manager.h"
#include "web_server.h"
#include "wifi_manager.h"
#if LIGHTGW_HAS_ZIGBEE
#include "zigbee_manager.h"
#include "zigbee_nvram_migration.h"
#endif

static const char *TAG = "light_gateway";

void app_main(void)
{
    diagnostics_init();
    ESP_LOGI(TAG, "Firmware %s, Stage %d, reset=%s, free_heap=%u, min_free_heap=%u",
             LIGHTGW_VERSION, LIGHTGW_STAGE, diagnostics_reset_reason(),
             (unsigned)esp_get_free_heap_size(), (unsigned)esp_get_minimum_free_heap_size());
    esp_err_t err = storage_manager_init();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Storage degraded: %s. No data erased; automatic scheduling may be disabled.",
                 esp_err_to_name(err));
    }
    err = backup_restore_recover_pending();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Pending import recovery failed: %s; data was not erased", esp_err_to_name(err));
    }
    ESP_ERROR_CHECK(settings_init());
    ESP_ERROR_CHECK(wifi_manager_start());
    ESP_ERROR_CHECK(time_manager_start());
#if LIGHTGW_HAS_ZIGBEE
    err = zigbee_nvram_prepare();
    if (err == ESP_OK) {
        ESP_ERROR_CHECK(zigbee_manager_start());
    } else {
        diagnostics_set_error(TAG, "Zigbee NVRAM preparation failed: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "Zigbee disabled to preserve NVRAM after migration error: %s",
                 esp_err_to_name(err));
    }
#endif
#if LIGHTGW_HAS_IR
    err = ir_manager_start();
    if (err != ESP_OK) {
        diagnostics_set_error(TAG, "IR subsystem disabled: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "IR subsystem disabled: %s; lighting and Web remain available", esp_err_to_name(err));
    }
#endif
#if LIGHTGW_HAS_RF433
    err = rf433_manager_start();
    if (err != ESP_OK) {
        diagnostics_set_error(TAG, "433 MHz receiver disabled: %s", esp_err_to_name(err));
        ESP_LOGE(TAG, "433 MHz receiver disabled: %s; all Core services remain available",
                 esp_err_to_name(err));
    }
#endif
#if LIGHTGW_HAS_CONTROL
    ESP_ERROR_CHECK(device_control_start());
#endif
    /* Optional modules are one-way clients of Core services. Their manager
       always returns success so missing experiments cannot prevent startup. */
    ESP_ERROR_CHECK(extension_manager_start());
#if LIGHTGW_HAS_SCHEDULER
    ESP_ERROR_CHECK(scheduler_start());
#endif
    err = web_server_start();
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Web server disabled after startup error: %s; local control services remain running",
                 esp_err_to_name(err));
    }
    diagnostics_record_memory_event("startup_complete");
    ESP_LOGI(TAG, "ESP32-C6 standalone light gateway Stage %d variant %s started",
             LIGHTGW_STAGE, LIGHTGW_VARIANT_NAME);
}
