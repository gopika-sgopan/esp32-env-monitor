#include "actuators.h"
#include "app_config.h"
#include "hal_gpio.h"
#include "hal_pwm.h"

void actuators_init(void)
{
    hal_gpio_init_output(PIN_LED_OK);
    hal_gpio_init_output(PIN_LED_ALERT);
    hal_gpio_init_output(PIN_BUZZER);
    hal_pwm_init(PIN_FAN, FAN_PWM_CHANNEL, FAN_PWM_FREQ_HZ);
}

void fan_set_percent(uint8_t percent)
{
    if (percent == 0) {
        hal_pwm_set_percent(FAN_PWM_CHANNEL, 0);
        return;
    }
    if (percent < FAN_MIN_PCT) percent = FAN_MIN_PCT;   /* motor needs a minimum duty to start */
    hal_pwm_set_percent(FAN_PWM_CHANNEL, percent);
}

void led_ok_set(bool on)    { hal_gpio_write(PIN_LED_OK, on); }
void led_alert_set(bool on) { hal_gpio_write(PIN_LED_ALERT, on); }
void buzzer_set(bool on)    { hal_gpio_write(PIN_BUZZER, on); }
