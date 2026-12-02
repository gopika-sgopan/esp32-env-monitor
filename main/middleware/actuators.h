#pragma once
#include <stdbool.h>
#include <stdint.h>

void actuators_init(void);
void fan_set_percent(uint8_t percent);   /* 0 = off, else clamped to FAN_MIN_PCT..100 */
void led_ok_set(bool on);
void led_alert_set(bool on);
void buzzer_set(bool on);
