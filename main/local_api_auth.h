#pragma once

#include <stdbool.h>
#include "esp_err.h"
#include "local_api_token.h"

esp_err_t local_api_auth_init(void);
bool local_api_auth_enabled(void);
bool local_api_auth_verify(const char *token);
esp_err_t local_api_auth_rotate(char output[LOCAL_API_TOKEN_HEX_LENGTH + 1]);
esp_err_t local_api_auth_revoke(void);
