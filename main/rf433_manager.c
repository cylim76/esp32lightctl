#include "rf433_manager.h"

#include <stdlib.h>
#include <string.h>
#include "app_config.h"
#include "driver/gpio.h"
#include "driver/rmt_rx.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define RF433_SYMBOL_CAPACITY       (RF433_MAX_PULSES / 2)
#define RF433_LEARN_REPEATS_REQUIRED 3U
#define RF433_MIN_VALID_PULSES       16U
#define RF433_TASK_STACK             4096U

_Static_assert(APP_RF433_RX_MIN_PULSE_NS <= 3000,
               "ESP32-C6 RMT RX hardware glitch filter must remain below about 3.18 us");

static const char *TAG = "rf433";
static rmt_channel_handle_t s_rx_channel;
static QueueHandle_t s_rx_queue;
static SemaphoreHandle_t s_mutex;
static rmt_symbol_word_t *s_symbols;
static rf433_status_t s_status;
static int64_t s_learning_deadline_us;
static volatile uint32_t s_queue_overruns;

static bool rx_done_callback(rmt_channel_handle_t channel,
                             const rmt_rx_done_event_data_t *event,
                             void *user_data)
{
    (void)channel;
    BaseType_t wake = pdFALSE;
    if (xQueueSendFromISR((QueueHandle_t)user_data, event, &wake) != pdTRUE) {
        /* Only the receive task mutates this ISR-safe counter outside the
           status mutex. A lost event is diagnostic-only and saturating. */
        if (s_queue_overruns != UINT32_MAX) ++s_queue_overruns;
    }
    return wake == pdTRUE;
}

static void set_error(const char *message)
{
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(50)) == pdTRUE) {
        strlcpy(s_status.last_error, message ? message : "unknown", sizeof(s_status.last_error));
        xSemaphoreGive(s_mutex);
    }
}

static void append_pulse(rf433_frame_t *frame, uint8_t level, uint16_t duration)
{
    if (!duration || frame->pulse_count >= RF433_MAX_PULSES) return;
    if (frame->pulse_count && frame->pulses[frame->pulse_count - 1].level == level) {
        uint32_t combined = frame->pulses[frame->pulse_count - 1].duration_us + duration;
        frame->pulses[frame->pulse_count - 1].duration_us = combined > UINT16_MAX ? UINT16_MAX : combined;
    } else {
        frame->pulses[frame->pulse_count].level = level;
        frame->pulses[frame->pulse_count].duration_us = duration;
        ++frame->pulse_count;
    }
    frame->total_duration_us += duration;
}

static void convert_capture(rf433_frame_t *frame, const rmt_rx_done_event_data_t *event)
{
    memset(frame, 0, sizeof(*frame));
    for (size_t i = 0; i < event->num_symbols && frame->pulse_count < RF433_MAX_PULSES; ++i) {
        append_pulse(frame, event->received_symbols[i].level0,
                     event->received_symbols[i].duration0);
        append_pulse(frame, event->received_symbols[i].level1,
                     event->received_symbols[i].duration1);
    }
    rf433_decode_frame(frame);
}

static void process_frame(const rf433_frame_t *frame)
{
    int64_t now = esp_timer_get_time();
    bool log_frame = false;
    if (xSemaphoreTake(s_mutex, portMAX_DELAY) != pdTRUE) return;
    if (s_status.frames_received != UINT32_MAX) ++s_status.frames_received;
    if (frame->pulse_count < RF433_MIN_VALID_PULSES) {
        if (s_status.noise_frames_dropped != UINT32_MAX) ++s_status.noise_frames_dropped;
        xSemaphoreGive(s_mutex);
        return;
    }
    s_status.last_frame = *frame;
    s_status.last_frame_uptime_ms = now / 1000;
    if (frame->protocol != RF433_PROTOCOL_RAW && s_status.frames_decoded != UINT32_MAX) {
        ++s_status.frames_decoded;
    }
    /* Raw RF noise can be frequent in the 433 MHz ISM band. Keep ordinary
       background captures in the RAM diagnostic counters, but only emit a
       serial line for a decoded frame or while the user is learning. */
    log_frame = frame->protocol != RF433_PROTOCOL_RAW || s_status.learning_active;

    if (s_status.learning_active) {
        if (now >= s_learning_deadline_us) {
            s_status.learning_active = false;
            strlcpy(s_status.last_error, "433 learning timed out without three matching frames",
                    sizeof(s_status.last_error));
        } else if (!s_status.learning_repeats ||
                   !rf433_frames_similar(&s_status.candidate, frame)) {
            s_status.candidate = *frame;
            s_status.learning_repeats = 1;
            s_status.candidate_ready = false;
        } else if (s_status.learning_repeats < RF433_LEARN_REPEATS_REQUIRED) {
            ++s_status.learning_repeats;
            if (s_status.learning_repeats >= RF433_LEARN_REPEATS_REQUIRED) {
                s_status.candidate_ready = true;
                s_status.learning_active = false;
                s_status.last_error[0] = '\0';
            }
        }
    }
    xSemaphoreGive(s_mutex);

    if (log_frame) {
        ESP_LOGI(TAG, "RX GPIO%d pulses=%u total=%luus protocol=%s bits=%u code=0x%llx",
                 APP_RF433_RX_GPIO, frame->pulse_count,
                 (unsigned long)frame->total_duration_us,
                 rf433_protocol_name(frame->protocol), frame->bit_count,
                 (unsigned long long)frame->decoded_value);
    }
}

static void receive_task(void *argument)
{
    (void)argument;
    const rmt_receive_config_t receive_config = {
        .signal_range_min_ns = APP_RF433_RX_MIN_PULSE_NS,
        .signal_range_max_ns = APP_RF433_RX_END_GAP_NS,
    };
    for (;;) {
        xQueueReset(s_rx_queue);
        esp_err_t err = rmt_receive(s_rx_channel, s_symbols,
                                    RF433_SYMBOL_CAPACITY * sizeof(*s_symbols),
                                    &receive_config);
        if (err != ESP_OK) {
            set_error(esp_err_to_name(err));
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        rmt_rx_done_event_data_t event;
        bool received = false;
        while (!received) {
            received = xQueueReceive(s_rx_queue, &event, pdMS_TO_TICKS(1000)) == pdTRUE;
            if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(20)) == pdTRUE) {
                if (s_status.learning_active && esp_timer_get_time() >= s_learning_deadline_us) {
                    s_status.learning_active = false;
                    strlcpy(s_status.last_error, "433 learning timed out without three matching frames",
                            sizeof(s_status.last_error));
                }
                xSemaphoreGive(s_mutex);
            }
        }
        if (received) {
            rf433_frame_t frame;
            convert_capture(&frame, &event);
            process_frame(&frame);
        }
    }
}

esp_err_t rf433_manager_start(void)
{
    if (s_rx_channel) return ESP_ERR_INVALID_STATE;
    s_mutex = xSemaphoreCreateMutex();
    s_rx_queue = xQueueCreate(2, sizeof(rmt_rx_done_event_data_t));
    s_symbols = calloc(RF433_SYMBOL_CAPACITY, sizeof(*s_symbols));
    if (!s_mutex || !s_rx_queue || !s_symbols) {
        if (s_mutex) vSemaphoreDelete(s_mutex);
        if (s_rx_queue) vQueueDelete(s_rx_queue);
        free(s_symbols);
        s_mutex = NULL;
        s_rx_queue = NULL;
        s_symbols = NULL;
        return ESP_ERR_NO_MEM;
    }

    rmt_rx_channel_config_t config = {
        .gpio_num = APP_RF433_RX_GPIO,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = APP_RF433_RESOLUTION_HZ,
        .mem_block_symbols = 48,
    };
    esp_err_t err = rmt_new_rx_channel(&config, &s_rx_channel);
    if (err != ESP_OK) goto fail;
    const rmt_rx_event_callbacks_t callbacks = {.on_recv_done = rx_done_callback};
    err = rmt_rx_register_event_callbacks(s_rx_channel, &callbacks, s_rx_queue);
    if (err != ESP_OK) goto fail;
    err = rmt_enable(s_rx_channel);
    if (err != ESP_OK) goto fail;
    err = gpio_set_pull_mode(APP_RF433_RX_GPIO, GPIO_FLOATING);
    if (err != ESP_OK) goto fail_enabled;

    memset(&s_status, 0, sizeof(s_status));
    s_status.initialized = true;
    s_status.listening = true;
    s_status.learning_repeats_required = RF433_LEARN_REPEATS_REQUIRED;
    if (xTaskCreate(receive_task, "rf433_rx", RF433_TASK_STACK, NULL, 5, NULL) != pdPASS) {
        err = ESP_ERR_NO_MEM;
        goto fail_enabled;
    }
    ESP_LOGI(TAG, "433MHz OOK receiver listening on GPIO%d at %luHz resolution",
             APP_RF433_RX_GPIO, (unsigned long)APP_RF433_RESOLUTION_HZ);
    return ESP_OK;

fail_enabled:
    rmt_disable(s_rx_channel);
fail:
    ESP_LOGE(TAG, "433MHz receiver initialization failed: %s", esp_err_to_name(err));
    if (s_rx_channel) rmt_del_channel(s_rx_channel);
    vSemaphoreDelete(s_mutex);
    vQueueDelete(s_rx_queue);
    free(s_symbols);
    s_rx_channel = NULL;
    s_mutex = NULL;
    s_rx_queue = NULL;
    s_symbols = NULL;
    return err;
}

esp_err_t rf433_manager_begin_learning(uint32_t timeout_seconds)
{
    if (!s_status.initialized || !s_mutex) return ESP_ERR_INVALID_STATE;
    if (timeout_seconds < 5 || timeout_seconds > 120) return ESP_ERR_INVALID_ARG;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    memset(&s_status.candidate, 0, sizeof(s_status.candidate));
    s_status.learning_active = true;
    s_status.candidate_ready = false;
    s_status.learning_repeats = 0;
    s_status.last_error[0] = '\0';
    s_learning_deadline_us = esp_timer_get_time() + (int64_t)timeout_seconds * 1000000LL;
    xSemaphoreGive(s_mutex);
    ESP_LOGI(TAG, "433 learning armed for %lu seconds; three matching frames required",
             (unsigned long)timeout_seconds);
    return ESP_OK;
}

esp_err_t rf433_manager_cancel_learning(void)
{
    if (!s_status.initialized || !s_mutex) return ESP_ERR_INVALID_STATE;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    s_status.learning_active = false;
    s_status.learning_repeats = 0;
    xSemaphoreGive(s_mutex);
    return ESP_OK;
}

void rf433_manager_get_status(rf433_status_t *status)
{
    if (!status) return;
    memset(status, 0, sizeof(*status));
    if (!s_mutex) return;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    *status = s_status;
    status->queue_overruns = s_queue_overruns;
    if (s_status.learning_active) {
        int64_t remaining = s_learning_deadline_us - esp_timer_get_time();
        status->learning_remaining_seconds = remaining > 0 ?
                                             (uint32_t)((remaining + 999999) / 1000000) : 0;
    }
    xSemaphoreGive(s_mutex);
}
