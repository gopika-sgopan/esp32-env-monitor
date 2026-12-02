/*
 * Smart Environmental Monitor - ESP32 / ESP-IDF
 *
 * Layers:  drivers/     -> thin HAL over ESP-IDF GPIO + LEDC PWM
 *          middleware/  -> DHT11, MQ-2, actuator drivers
 *          app/         -> circular log, threshold logic, FreeRTOS tasks
 *
 * sensor_task : reads sensors every SENSOR_PERIOD_MS, logs to ring buffer,
 *               publishes latest sample via a 1-item queue.
 * control_task: every CONTROL_PERIOD_MS applies thresholds to fan/LEDs/buzzer.
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_timer.h"

#include "app_config.h"
#include "dht11.h"
#include "mq2.h"
#include "actuators.h"
#include "ring_buffer.h"

static const char *TAG = "env_mon";

static QueueHandle_t s_latest_q;   /* length 1, always holds newest sample */
static ring_t        s_log;

static void dump_log(void)
{
    ESP_LOGI(TAG, "---- log dump (%u samples, oldest first) ----", (unsigned)ring_count(&s_log));
    sample_t s;
    for (size_t i = 0; ring_get(&s_log, i, &s); i++) {
        ESP_LOGI(TAG, "[%2u] t=%lldms T=%dC H=%d%% gas=%d",
                 (unsigned)i, (long long)s.ts_ms, s.temp_c, s.hum_pct, s.gas_raw);
    }
}

static void sensor_task(void *arg)
{
    vTaskDelay(pdMS_TO_TICKS(1500));          /* DHT11 power-up settle time */
    uint32_t n = 0;

    while (1) {
        int t = 0, h = 0;
        esp_err_t err = dht11_read(PIN_DHT11, &t, &h);
        if (err == ESP_OK) {
            sample_t s = {
                .temp_c  = (int16_t)t,
                .hum_pct = (int16_t)h,
                .gas_raw = (int16_t)mq2_read_raw(),
                .ts_ms   = esp_timer_get_time() / 1000,
            };
            ring_push(&s_log, &s);
            xQueueOverwrite(s_latest_q, &s);
            ESP_LOGI(TAG, "T=%dC H=%d%% gas_raw=%d", s.temp_c, s.hum_pct, s.gas_raw);

            if (++n % LOG_DUMP_EVERY == 0) dump_log();
        } else {
            ESP_LOGW(TAG, "DHT11 read failed: %s", esp_err_to_name(err));
        }
        vTaskDelay(pdMS_TO_TICKS(SENSOR_PERIOD_MS));
    }
}

static uint8_t fan_percent_for(int temp_c)
{
    if (temp_c < TEMP_FAN_ON_C)    return 0;
    if (temp_c >= TEMP_FAN_FULL_C) return 100;
    return FAN_MIN_PCT + (temp_c - TEMP_FAN_ON_C) * (100 - FAN_MIN_PCT)
                         / (TEMP_FAN_FULL_C - TEMP_FAN_ON_C);
}

static void control_task(void *arg)
{
    bool beep = false;

    while (1) {
        sample_t s;
        if (xQueuePeek(s_latest_q, &s, 0) == pdTRUE) {
            bool warmed_up  = (esp_timer_get_time() / 1000000) >= GAS_WARMUP_S;
            bool gas_alert  = warmed_up && (s.gas_raw > GAS_ALERT_RAW);
            bool temp_alert = (s.temp_c >= TEMP_ALERT_C);
            bool alert      = gas_alert || temp_alert;

            fan_set_percent(gas_alert ? 100 : fan_percent_for(s.temp_c)); /* ventilate on gas */
            led_ok_set(!alert);
            led_alert_set(alert);

            if (alert) { beep = !beep; buzzer_set(beep); }   /* beeping pattern */
            else       { beep = false; buzzer_set(false); }
        }
        vTaskDelay(pdMS_TO_TICKS(CONTROL_PERIOD_MS));
    }
}

void app_main(void)
{
    ring_init(&s_log);
    s_latest_q = xQueueCreate(1, sizeof(sample_t));

    actuators_init();
    mq2_init();
    dht11_init(PIN_DHT11);

    led_ok_set(true);
    ESP_LOGI(TAG, "Environmental monitor started (gas alarm disabled for %d s warm-up)", GAS_WARMUP_S);

    xTaskCreate(sensor_task,  "sensor_task",  4096, NULL, 5, NULL);
    xTaskCreate(control_task, "control_task", 4096, NULL, 4, NULL);
}
