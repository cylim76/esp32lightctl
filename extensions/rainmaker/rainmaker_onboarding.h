#pragma once

#include <stdbool.h>
#include <stddef.h>
#include "esp_err.h"

typedef esp_err_t (*rainmaker_onboarding_save_wifi_fn)(const char *ssid,
                                                        const char *password);

typedef struct {
    bool active;
    char service_name[20];
    char pop[16];
    char last_error[96];
} rainmaker_onboarding_status_t;

esp_err_t rainmaker_onboarding_start(rainmaker_onboarding_save_wifi_fn save_wifi);
void rainmaker_onboarding_get_status(rainmaker_onboarding_status_t *status);
