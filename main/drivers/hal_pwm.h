#pragma once
#include <stdint.h>
#include "driver/gpio.h"
#include "driver/ledc.h"

void hal_pwm_init(gpio_num_t pin, ledc_channel_t channel, uint32_t freq_hz);
void hal_pwm_set_percent(ledc_channel_t channel, uint8_t percent);
