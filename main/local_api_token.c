#include "local_api_token.h"

#include <string.h>
#include "mbedtls/sha256.h"

bool local_api_token_valid(const char *token)
{
    if (!token || strlen(token) != LOCAL_API_TOKEN_HEX_LENGTH) return false;
    for (size_t i = 0; i < LOCAL_API_TOKEN_HEX_LENGTH; ++i) {
        const char value = token[i];
        if (!((value >= '0' && value <= '9') || (value >= 'a' && value <= 'f'))) return false;
    }
    return true;
}

void local_api_token_encode(const uint8_t raw[LOCAL_API_TOKEN_BYTES],
                            char output[LOCAL_API_TOKEN_HEX_LENGTH + 1])
{
    static const char hex[] = "0123456789abcdef";
    if (!raw || !output) return;
    for (size_t i = 0; i < LOCAL_API_TOKEN_BYTES; ++i) {
        output[i * 2] = hex[raw[i] >> 4];
        output[i * 2 + 1] = hex[raw[i] & 0x0f];
    }
    output[LOCAL_API_TOKEN_HEX_LENGTH] = '\0';
}

esp_err_t local_api_token_digest(const char *token,
                                 uint8_t output[LOCAL_API_TOKEN_DIGEST_BYTES])
{
    if (!local_api_token_valid(token) || !output) return ESP_ERR_INVALID_ARG;
    return mbedtls_sha256((const unsigned char *)token, LOCAL_API_TOKEN_HEX_LENGTH,
                          output, 0) == 0 ? ESP_OK : ESP_FAIL;
}

bool local_api_token_matches(const char *token,
                             const uint8_t expected[LOCAL_API_TOKEN_DIGEST_BYTES])
{
    if (!expected) return false;
    uint8_t actual[LOCAL_API_TOKEN_DIGEST_BYTES];
    if (local_api_token_digest(token, actual) != ESP_OK) return false;
    uint8_t difference = 0;
    for (size_t i = 0; i < sizeof(actual); ++i) difference |= actual[i] ^ expected[i];
    memset(actual, 0, sizeof(actual));
    return difference == 0;
}
