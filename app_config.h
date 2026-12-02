#pragma once
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"

/* ---------- Pins (ESP32 DevKit) ---------- */
#define PIN_DHT11        GPIO_NUM_4
#define MQ2_ADC_CHANNEL  ADC_CHANNEL_6      /* GPIO34 = ADC1_CH6 (input only) */
#define PIN_FAN          GPIO_NUM_18        /* -> 330R -> BC547 base          */
#define PIN_BUZZER       GPIO_NUM_27
#define PIN_LED_OK       GPIO_NUM_25        /* green, with 220R               */
#define PIN_LED_ALERT    GPIO_NUM_26        /* red, with 220R/330R            */

/* ---------- Fan PWM ---------- */
#define FAN_PWM_CHANNEL  LEDC_CHANNEL_0
#define FAN_PWM_FREQ_HZ  2000
#define FAN_MIN_PCT      40                 /* below this the motor may not start */

/* ---------- Thresholds (tune after testing) ---------- */
#define TEMP_FAN_ON_C    30                 /* fan starts at FAN_MIN_PCT          */
#define TEMP_FAN_FULL_C  36                 /* fan at 100% from here              */
#define TEMP_ALERT_C     40                 /* red LED + buzzer                   */
#define GAS_ALERT_RAW    1200               /* MQ-2 ADC raw; CALIBRATE (see README) */
#define GAS_WARMUP_S     60                 /* ignore gas alarm while sensor warms up */

/* ---------- Timing ---------- */
#define SENSOR_PERIOD_MS   2000             /* DHT11 needs >= 1 s between reads   */
#define CONTROL_PERIOD_MS  500
#define LOG_DUMP_EVERY     10               /* dump circular buffer every N samples */
