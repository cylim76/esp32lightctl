#pragma once

#include <stdint.h>
#include "esp_err.h"
#include "rf433_manager.h"

esp_err_t rf433_storage_load(uint8_t index, rf433_remote_profile_t *profile);
esp_err_t rf433_storage_save(uint8_t index, const rf433_remote_profile_t *profile);
esp_err_t rf433_storage_delete(uint8_t index);
