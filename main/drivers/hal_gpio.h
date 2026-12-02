#pragma once
#include <stdbool.h>
#include "driver/gpio.h"

void hal_gpio_init_output(gpio_num_t pin);
void hal_gpio_write(gpio_num_t pin, bool level);
