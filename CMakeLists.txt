idf_component_register(
    SRCS
        "app/main.c"
        "app/ring_buffer.c"
        "drivers/hal_gpio.c"
        "drivers/hal_pwm.c"
        "middleware/dht11.c"
        "middleware/mq2.c"
        "middleware/actuators.c"
    INCLUDE_DIRS "." "app" "drivers" "middleware"
    REQUIRES driver esp_adc esp_timer esp_rom freertos log
)
