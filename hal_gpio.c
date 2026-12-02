#include "hal_gpio.h"

void hal_gpio_init_output(gpio_num_t pin)
{
    gpio_reset_pin(pin);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_set_level(pin, 0);
}

void hal_gpio_write(gpio_num_t pin, bool level)
{
    gpio_set_level(pin, level ? 1 : 0);
}
