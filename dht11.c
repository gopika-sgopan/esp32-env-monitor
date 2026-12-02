/*
 * DHT11 single-wire driver (bit-banged).
 * Protocol: host pulls line low >= 18 ms, releases it; sensor answers with
 * 80 us low + 80 us high, then sends 40 bits. Each bit = 50 us low, then a
 * high pulse: ~26 us = '0', ~70 us = '1'. Frame = hum_int, hum_dec,
 * temp_int, temp_dec, checksum.
 */
#include "dht11.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;

/* Wait while the pin stays at 'level'. Returns elapsed us, or -1 on timeout. */
static int wait_while_level(gpio_num_t pin, int level, int timeout_us)
{
    int64_t start = esp_timer_get_time();
    while (gpio_get_level(pin) == level) {
        if ((esp_timer_get_time() - start) > timeout_us) {
            return -1;
        }
    }
    return (int)(esp_timer_get_time() - start);
}

esp_err_t dht11_init(gpio_num_t pin)
{
    gpio_reset_pin(pin);
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);
    gpio_set_direction(pin, GPIO_MODE_INPUT_OUTPUT_OD);  /* open-drain, readable */
    gpio_set_level(pin, 1);
    return ESP_OK;
}

esp_err_t dht11_read(gpio_num_t pin, int *temp_c, int *humidity)
{
    uint8_t d[5] = {0};
    int err = 0;

    /* Start signal */
    gpio_set_level(pin, 0);
    esp_rom_delay_us(20000);               /* 20 ms low */

    /* Timing-critical part: keep interrupts off (~5 ms) */
    portENTER_CRITICAL(&s_mux);
    gpio_set_level(pin, 1);                /* release line */
    esp_rom_delay_us(30);

    if (wait_while_level(pin, 1, 60) < 0)        err = 1;  /* wait sensor pull low   */
    else if (wait_while_level(pin, 0, 100) < 0)  err = 1;  /* 80 us low              */
    else if (wait_while_level(pin, 1, 100) < 0)  err = 1;  /* 80 us high             */
    else {
        for (int i = 0; i < 40; i++) {
            if (wait_while_level(pin, 0, 80) < 0) { err = 1; break; }   /* 50 us low */
            int high_us = wait_while_level(pin, 1, 100);                /* data pulse */
            if (high_us < 0) { err = 1; break; }
            d[i / 8] <<= 1;
            if (high_us > 40) d[i / 8] |= 1;
        }
    }
    portEXIT_CRITICAL(&s_mux);

    gpio_set_level(pin, 1);
    if (err) return ESP_ERR_TIMEOUT;

    if (((d[0] + d[1] + d[2] + d[3]) & 0xFF) != d[4]) return ESP_ERR_INVALID_CRC;

    *humidity = d[0];
    *temp_c   = d[2];
    return ESP_OK;
}
