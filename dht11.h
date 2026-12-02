#pragma once
#include "esp_err.h"
#include "driver/gpio.h"

esp_err_t dht11_init(gpio_num_t pin);
/* Returns ESP_OK, ESP_ERR_TIMEOUT (no/bad signal) or ESP_ERR_INVALID_CRC (checksum fail) */
esp_err_t dht11_read(gpio_num_t pin, int *temp_c, int *humidity);
