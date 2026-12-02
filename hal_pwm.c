#include "hal_pwm.h"

#define PWM_RESOLUTION   LEDC_TIMER_8_BIT   /* duty 0..255 */
#define PWM_MAX_DUTY     255

void hal_pwm_init(gpio_num_t pin, ledc_channel_t channel, uint32_t freq_hz)
{
    ledc_timer_config_t timer = {
        .speed_mode      = LEDC_LOW_SPEED_MODE,
        .duty_resolution = PWM_RESOLUTION,
        .timer_num       = LEDC_TIMER_0,
        .freq_hz         = freq_hz,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t ch = {
        .gpio_num   = pin,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel    = channel,
        .timer_sel  = LEDC_TIMER_0,
        .duty       = 0,
        .hpoint     = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ch));
}

void hal_pwm_set_percent(ledc_channel_t channel, uint8_t percent)
{
    if (percent > 100) percent = 100;
    uint32_t duty = ((uint32_t)percent * PWM_MAX_DUTY) / 100;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, channel, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, channel);
}
