#include "rainmaker_onboarding.h"

#include <string.h>
#include <stdio.h>
#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "network_provisioning/manager.h"
#include "network_provisioning/scheme_ble.h"

#define RAINMAKER_ONBOARDING_POP "admin123"

static const char *TAG = "rainmaker_prov";
static rainmaker_onboarding_status_t s_status = {.last_error = "not started"};
static rainmaker_onboarding_save_wifi_fn s_save_wifi;
static bool s_handler_registered;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

static void set_error(const char *message)
{
    portENTER_CRITICAL(&s_lock);
    strlcpy(s_status.last_error, message ? message : "unknown", sizeof(s_status.last_error));
    portEXIT_CRITICAL(&s_lock);
}

static void provisioning_event(void *arg, esp_event_base_t base, int32_t event_id,
                               void *event_data)
{
    (void)arg;
    if (base != NETWORK_PROV_EVENT) return;
    if (event_id == NETWORK_PROV_START) {
        portENTER_CRITICAL(&s_lock);
        s_status.active = true;
        strlcpy(s_status.last_error, "none", sizeof(s_status.last_error));
        portEXIT_CRITICAL(&s_lock);
        ESP_LOGI(TAG, "RainMaker BLE onboarding started: name=%s pop=%s",
                 s_status.service_name, s_status.pop);
    } else if (event_id == NETWORK_PROV_WIFI_CRED_RECV && event_data) {
        const wifi_sta_config_t *credentials = event_data;
        char ssid[sizeof(credentials->ssid) + 1] = {0};
        char password[sizeof(credentials->password) + 1] = {0};
        memcpy(ssid, credentials->ssid, sizeof(credentials->ssid));
        memcpy(password, credentials->password, sizeof(credentials->password));
        esp_err_t err = s_save_wifi ? s_save_wifi(ssid, password) : ESP_ERR_INVALID_STATE;
        memset(password, 0, sizeof(password));
        if (err != ESP_OK) {
            set_error("received Wi-Fi credentials but Core persistence failed");
            ESP_LOGE(TAG, "Failed to persist app-provisioned Wi-Fi: %s",
                     esp_err_to_name(err));
        } else {
            ESP_LOGI(TAG, "App-provisioned Wi-Fi saved for SSID '%s'", ssid);
        }
    } else if (event_id == NETWORK_PROV_WIFI_CRED_FAIL) {
        set_error("RainMaker App Wi-Fi provisioning failed");
    } else if (event_id == NETWORK_PROV_WIFI_CRED_SUCCESS) {
        ESP_LOGI(TAG, "RainMaker App Wi-Fi provisioning succeeded");
    } else if (event_id == NETWORK_PROV_END) {
        portENTER_CRITICAL(&s_lock);
        s_status.active = false;
        portEXIT_CRITICAL(&s_lock);
        esp_err_t err = network_prov_mgr_deinit();
        if (err != ESP_OK) {
            set_error("BLE provisioning cleanup failed");
            ESP_LOGW(TAG, "Provisioning manager deinit failed: %s", esp_err_to_name(err));
        }
    }
}

esp_err_t rainmaker_onboarding_start(rainmaker_onboarding_save_wifi_fn save_wifi)
{
    portENTER_CRITICAL(&s_lock);
    bool already_active = s_status.active;
    portEXIT_CRITICAL(&s_lock);
    if (already_active) return ESP_OK;
    if (!save_wifi) return ESP_ERR_INVALID_ARG;
    s_save_wifi = save_wifi;

    if (!s_handler_registered) {
        esp_err_t err = esp_event_handler_register(NETWORK_PROV_EVENT, ESP_EVENT_ANY_ID,
                                                   provisioning_event, NULL);
        if (err != ESP_OK) return err;
        s_handler_registered = true;
    }

    uint8_t mac[6];
    esp_err_t err = esp_read_mac(mac, ESP_MAC_WIFI_STA);
    if (err != ESP_OK) return err;
    snprintf(s_status.service_name, sizeof(s_status.service_name), "PROV_%02X%02X%02X",
             mac[3], mac[4], mac[5]);
    strlcpy(s_status.pop, RAINMAKER_ONBOARDING_POP, sizeof(s_status.pop));

    const network_prov_mgr_config_t config = {
        .scheme = network_prov_scheme_ble,
        .scheme_event_handler = NETWORK_PROV_SCHEME_BLE_EVENT_HANDLER_FREE_BTDM,
    };
    err = network_prov_mgr_init(config);
    if (err != ESP_OK) {
        set_error("BLE provisioning manager init failed");
        return err;
    }
    err = network_prov_mgr_start_provisioning(NETWORK_PROV_SECURITY_1,
                                               RAINMAKER_ONBOARDING_POP,
                                               s_status.service_name, NULL);
    if (err != ESP_OK) {
        set_error("BLE provisioning start failed");
        network_prov_mgr_deinit();
        return err;
    }
    return ESP_OK;
}

void rainmaker_onboarding_get_status(rainmaker_onboarding_status_t *status)
{
    if (!status) return;
    portENTER_CRITICAL(&s_lock);
    *status = s_status;
    portEXIT_CRITICAL(&s_lock);
}
