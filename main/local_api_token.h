#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#define LOCAL_API_TOKEN_BYTES 32
#define LOCAL_API_TOKEN_HEX_LENGTH (LOCAL_API_TOKEN_BYTES * 2)
#define LOCAL_API_TOKEN_DIGEST_BYTES 32

bool local_api_token_valid(const char *token);
void local_api_token_encode(const uint8_t raw[LOCAL_API_TOKEN_BYTES],
                            char output[LOCAL_API_TOKEN_HEX_LENGTH + 1]);
esp_err_t local_api_token_digest(const char *token,
                                 uint8_t output[LOCAL_API_TOKEN_DIGEST_BYTES]);
bool local_api_token_matches(const char *token,
                             const uint8_t expected[LOCAL_API_TOKEN_DIGEST_BYTES]);
