#include "app_ledattn.h"
#include "driver/gpio.h"
#include "esp_err.h"

void appled_init(void)
{
    gpio_config_t io_conf = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << ATTN_LED_PIN),
        .intr_type = GPIO_INTR_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));
    ESP_ERROR_CHECK(gpio_set_level((gpio_num_t)ATTN_LED_PIN, 0));
}

void appled_set(bool state)
{
    ESP_ERROR_CHECK(
        gpio_set_level((gpio_num_t)ATTN_LED_PIN, state ? 1 : 0)
    );
}
