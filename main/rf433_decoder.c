#include "rf433_decoder.h"

#include <string.h>

#define RF433_MIN_SOFTWARE_PULSE_US 80U

const char *rf433_protocol_name(rf433_protocol_t protocol)
{
    switch (protocol) {
    case RF433_PROTOCOL_EV1527_LIKE: return "EV1527-like";
    case RF433_PROTOCOL_PT2262_LIKE: return "PT2262-like";
    default: return "RAW/OOK";
    }
}

static uint16_t estimate_short_pulse(const rf433_frame_t *frame, size_t start)
{
    uint16_t sorted[RF433_MAX_PULSES];
    size_t count = 0;
    for (size_t i = start; i < frame->pulse_count && count < RF433_MAX_PULSES; ++i) {
        uint16_t value = frame->pulses[i].duration_us;
        if (value >= RF433_MIN_SOFTWARE_PULSE_US && value < 5000U) sorted[count++] = value;
    }
    if (count < 16) return 0;
    for (size_t i = 1; i < count; ++i) {
        uint16_t value = sorted[i];
        size_t j = i;
        while (j && sorted[j - 1] > value) {
            sorted[j] = sorted[j - 1];
            --j;
        }
        sorted[j] = value;
    }
    /* The lower half of common OOK frames is the short timing population.
       Its median is resistant to a few short noise pulses. */
    return sorted[count / 4];
}

static bool duration_class(uint16_t duration, uint16_t base, bool *is_long)
{
    if (!base || !is_long) return false;
    uint32_t scaled = (uint32_t)duration * 100U / base;
    if (scaled >= 55U && scaled <= 175U) {
        *is_long = false;
        return true;
    }
    if (scaled >= 190U && scaled <= 480U) {
        *is_long = true;
        return true;
    }
    return false;
}

static bool decode_binary_pairs(rf433_frame_t *frame, size_t start, uint16_t base)
{
    uint64_t value = 0;
    uint8_t bits = 0;
    uint8_t active_level = frame->pulses[start].level;
    for (size_t i = start; i + 1 < frame->pulse_count && bits < 64; i += 2) {
        if (frame->pulses[i].level != active_level ||
            frame->pulses[i + 1].level == active_level) break;
        bool first_long = false;
        bool second_long = false;
        if (!duration_class(frame->pulses[i].duration_us, base, &first_long) ||
            !duration_class(frame->pulses[i + 1].duration_us, base, &second_long) ||
            first_long == second_long) break;
        value = (value << 1) | (first_long ? 1U : 0U);
        ++bits;
    }
    if (bits < 20 || bits > 32) return false;
    frame->active_level = active_level;
    frame->bit_count = bits;
    frame->decoded_value = value;
    return true;
}

static bool decode_tristate(rf433_frame_t *frame, size_t start, uint16_t base)
{
    if (frame->bit_count != 24 || start + 48 > frame->pulse_count) return false;
    size_t trit_count = 0;
    for (size_t i = start; i + 3 < frame->pulse_count && trit_count < 12; i += 4) {
        bool timing[4];
        for (int p = 0; p < 4; ++p) {
            if (!duration_class(frame->pulses[i + p].duration_us, base, &timing[p])) return false;
        }
        char trit = '\0';
        if (!timing[0] && timing[1] && !timing[2] && timing[3]) trit = '0';
        else if (timing[0] && !timing[1] && timing[2] && !timing[3]) trit = '1';
        else if (!timing[0] && timing[1] && timing[2] && !timing[3]) trit = 'F';
        else return false;
        frame->tri_state[trit_count++] = trit;
    }
    frame->tri_state[trit_count] = '\0';
    return trit_count == 12;
}

bool rf433_decode_frame(rf433_frame_t *frame)
{
    if (!frame || frame->pulse_count < 40) return false;
    frame->protocol = RF433_PROTOCOL_RAW;
    frame->bit_count = 0;
    frame->decoded_value = 0;
    frame->base_pulse_us = 0;
    frame->tri_state[0] = '\0';

    /* A capture can begin with the tail of the idle/sync level. Try the first
       few alternating pairs and retain the first credible 20..32 bit frame. */
    size_t limit = frame->pulse_count < 8 ? frame->pulse_count : 8;
    for (size_t start = 0; start + 40 <= frame->pulse_count && start < limit; ++start) {
        uint16_t base = estimate_short_pulse(frame, start);
        if (!base || !decode_binary_pairs(frame, start, base)) continue;
        frame->base_pulse_us = base;
        if (decode_tristate(frame, start, base)) frame->protocol = RF433_PROTOCOL_PT2262_LIKE;
        else frame->protocol = RF433_PROTOCOL_EV1527_LIKE;
        return true;
    }
    return false;
}

static bool duration_close(uint16_t left, uint16_t right)
{
    uint32_t larger = left > right ? left : right;
    uint32_t smaller = left > right ? right : left;
    return larger - smaller <= larger / 3U + 40U;
}

static bool raw_frames_match_at_offset(const rf433_frame_t *left,
                                       const rf433_frame_t *right,
                                       int offset)
{
    size_t left_start = offset < 0 ? (size_t)(-offset) : 0;
    size_t right_start = offset > 0 ? (size_t)offset : 0;
    size_t left_available = left->pulse_count - left_start;
    size_t right_available = right->pulse_count - right_start;
    size_t compare = left_available < right_available ? left_available : right_available;
    if (compare < 16) return false;
    for (size_t i = 0; i < compare; ++i) {
        const rf433_pulse_t *a = &left->pulses[left_start + i];
        const rf433_pulse_t *b = &right->pulses[right_start + i];
        if (a->level != b->level || !duration_close(a->duration_us, b->duration_us)) return false;
    }
    return true;
}

bool rf433_frames_similar(const rf433_frame_t *left, const rf433_frame_t *right)
{
    if (!left || !right) return false;
    if (left->bit_count && right->bit_count) {
        uint8_t difference = left->bit_count > right->bit_count ?
                             left->bit_count - right->bit_count :
                             right->bit_count - left->bit_count;
        /* Captures of a code with a leading zero can occasionally decode as
           23 or 24 bits. Treat that one-bit length variation as the same
           remote only when the decoded value and protocol agree. */
        return difference <= 1 && left->protocol == right->protocol &&
               left->decoded_value == right->decoded_value;
    }
    if (left->pulse_count < 16 || right->pulse_count < 16) return false;
    size_t difference = left->pulse_count > right->pulse_count ?
                        left->pulse_count - right->pulse_count :
                        right->pulse_count - left->pulse_count;
    if (difference > 2) return false;
    /* RMT can begin a raw capture one or two edges later depending on where
       the receiver left its idle level. Match a small phase offset while
       still requiring at least 16 consecutive, level-correct pulses. */
    for (int offset = -2; offset <= 2; ++offset) {
        if (raw_frames_match_at_offset(left, right, offset)) return true;
    }
    return false;
}
