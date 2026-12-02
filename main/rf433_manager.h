#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "rf433_decoder.h"

typedef struct {
    bool initialized;
    bool listening;
    bool learning_active;
    bool candidate_ready;
    uint8_t learning_repeats;
    uint8_t learning_repeats_required;
    uint32_t learning_remaining_seconds;
    uint32_t frames_received;
    uint32_t frames_decoded;
    uint32_t noise_frames_dropped;
    uint32_t queue_overruns;
    int64_t last_frame_uptime_ms;
    char last_error[96];
    rf433_frame_t last_frame;
    rf433_frame_t candidate;
} rf433_status_t;

esp_err_t rf433_manager_start(void);
esp_err_t rf433_manager_begin_learning(uint32_t timeout_seconds);
esp_err_t rf433_manager_cancel_learning(void);
void rf433_manager_get_status(rf433_status_t *status);

