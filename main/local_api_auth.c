#include "local_api_auth.h"

#include <string.h>
#include "esp_log.h"
#include "esp_random.h"
#include "nvs.h"
#include "storage_manager.h"

#define LOCAL_API_NVS_NAMESPACE "local_api"
#define LOCAL_API_NVS_DIGEST_KEY "token_sha"
#define LOCAL_API_NVS_SCHEMA_KEY "schema"
#define LOCAL_API_SCHEMA_VERSION 1

static const char *TAG = "local_api_auth";
static uint8_t s_digest[LOCAL_API_TOKEN_DIGEST_BYTES];
static bool s_enabled;

esp_err_t local_api_auth_init(void)
{
    memset(s_digest, 0, sizeof(s_digest));
    s_enabled = false;
    if (!storage_manager_primary_ready()) return ESP_ERR_INVALID_STATE;

    nvs_handle_t nvs;
    esp_err_t err = nvs_open(LOCAL_API_NVS_NAMESPACE, NVS_READONLY, &nvs);
    if (err == ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    if (err != ESP_OK) return err;
    uint8_t schema = 0;
    size_t length = sizeof(s_digest);
    esp_err_t schema_err = nvs_get_u8(nvs, LOCAL_API_NVS_SCHEMA_KEY, &schema);
    err = nvs_get_blob(nvs, LOCAL_API_NVS_DIGEST_KEY, s_digest, &length);
    nvs_close(nvs);
    if (err == ESP_ERR_NVS_NOT_FOUND) return ESP_OK;
    if (err != ESP_OK || length != sizeof(s_digest) || schema_err != ESP_OK ||
        schema != LOCAL_API_SCHEMA_VERSION) {
        memset(s_digest, 0, sizeof(s_digest));
        storage_manager_record_corruption("nvs", "local_api token verifier");
        return err == ESP_OK ? ESP_ERR_INVALID_STATE : err;
    }
    s_enabled = true;
    ESP_LOGI(TAG, "Local device-control API token verifier loaded");
    return ESP_OK;
}

bool local_api_auth_enabled(void)
{
    return s_enabled;
}

bool local_api_auth_verify(const char *token)
{
    return s_enabled && local_api_token_matches(token, s_digest);
}

esp_err_t local_api_auth_rotate(char output[LOCAL_API_TOKEN_HEX_LENGTH + 1])
{
    if (!output || !storage_manager_primary_ready()) return ESP_ERR_INVALID_STATE;
    uint8_t raw[LOCAL_API_TOKEN_BYTES];
    uint8_t digest[LOCAL_API_TOKEN_DIGEST_BYTES];
    esp_fill_random(raw, sizeof(raw));
    local_api_token_encode(raw, output);
    memset(raw, 0, sizeof(raw));
    esp_err_t err = local_api_token_digest(output, digest);
    if (err != ESP_OK) return err;

    nvs_handle_t nvs;
    err = nvs_open(LOCAL_API_NVS_NAMESPACE, NVS_READWRITE, &nvs);
    bool opened = err == ESP_OK;
    if (err == ESP_OK) err = nvs_set_u8(nvs, LOCAL_API_NVS_SCHEMA_KEY, LOCAL_API_SCHEMA_VERSION);
    if (err == ESP_OK) err = nvs_set_blob(nvs, LOCAL_API_NVS_DIGEST_KEY, digest, sizeof(digest));
    if (err == ESP_OK) err = nvs_commit(nvs);
    if (opened) nvs_close(nvs);
    storage_manager_record_write("nvs", "local_api_token_rotate", err, true);
    if (err == ESP_OK) {
        memcpy(s_digest, digest, sizeof(s_digest));
        s_enabled = true;
        ESP_LOGI(TAG, "Local device-control API token rotated");
    } else {
        memset(output, 0, LOCAL_API_TOKEN_HEX_LENGTH + 1);
    }
    memset(digest, 0, sizeof(digest));
    return err;
}

esp_err_t local_api_auth_revoke(void)
{
    if (!storage_manager_primary_ready()) return ESP_ERR_INVALID_STATE;
    if (!s_enabled) {
        storage_manager_record_write("nvs", "local_api_token_revoke", ESP_OK, false);
        return ESP_OK;
    }
    nvs_handle_t nvs;
    esp_err_t err = nvs_open(LOCAL_API_NVS_NAMESPACE, NVS_READWRITE, &nvs);
    if (err == ESP_OK) {
        err = nvs_erase_key(nvs, LOCAL_API_NVS_DIGEST_KEY);
        if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
        if (err == ESP_OK) err = nvs_commit(nvs);
        nvs_close(nvs);
    }
    storage_manager_record_write("nvs", "local_api_token_revoke", err, true);
    if (err == ESP_OK) {
        memset(s_digest, 0, sizeof(s_digest));
        s_enabled = false;
        ESP_LOGI(TAG, "Local device-control API token revoked");
    }
    return err;
}
