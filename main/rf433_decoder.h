#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RF433_MAX_PULSES 160
#define RF433_MAX_TRITS  16

typedef enum {
    RF433_PROTOCOL_RAW = 0,
    RF433_PROTOCOL_EV1527_LIKE,
    RF433_PROTOCOL_PT2262_LIKE,
} rf433_protocol_t;

typedef struct {
    uint16_t duration_us;
    uint8_t level;
} rf433_pulse_t;

typedef struct {
    rf433_protocol_t protocol;
    uint8_t active_level;
    uint8_t bit_count;
    uint64_t decoded_value;
    uint16_t base_pulse_us;
    uint16_t pulse_count;
    uint32_t total_duration_us;
    char tri_state[RF433_MAX_TRITS + 1];
    rf433_pulse_t pulses[RF433_MAX_PULSES];
} rf433_frame_t;

const char *rf433_protocol_name(rf433_protocol_t protocol);
bool rf433_decode_frame(rf433_frame_t *frame);
bool rf433_frames_similar(const rf433_frame_t *left, const rf433_frame_t *right);

