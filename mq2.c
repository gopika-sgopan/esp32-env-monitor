#include "mq2.h"
#include "app_config.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"

#define MQ2_SAMPLES 16

static adc_oneshot_unit_handle_t s_adc;

void mq2_init(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = { .unit_id = ADC_UNIT_1 };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &s_adc));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten    = ADC_ATTEN_DB_12,   /* if not found in your IDF version, use ADC_ATTEN_DB_11 */
        .bitwidth = ADC_BITWIDTH_DEFAULT,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, MQ2_ADC_CHANNEL, &chan_cfg));
}

int mq2_read_raw(void)
{
    int sum = 0, v = 0;
    for (int i = 0; i < MQ2_SAMPLES; i++) {
        if (adc_oneshot_read(s_adc, MQ2_ADC_CHANNEL, &v) == ESP_OK) sum += v;
    }
    return sum / MQ2_SAMPLES;          /* averaging reduces ADC noise */
}
