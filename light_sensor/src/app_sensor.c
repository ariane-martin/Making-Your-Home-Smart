
#include "app_sensor.h"

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#define TAG "app.sensor"

static bool light_level_low = false;
static light_changed_f light_changed_cb = NULL;

static void read_light(void *arg)
{
    int previous_state = -1;

    while (1)
    {
        int sensor_value = gpio_get_level(LIGHT_SENSOR_PIN);
        bool is_dark = (sensor_value == DARK_LEVEL);

        if (previous_state != (int)is_dark)
        {
            light_level_low = is_dark;
            previous_state = (int)is_dark;

            ESP_LOGI(TAG, "%s - LDR=%d",
                     is_dark ? "DARK" : "BRIGHT",
                     sensor_value);

            if (light_changed_cb != NULL)
            {
                light_changed_cb(is_dark);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void init_hw(light_changed_f callback)
{
    light_changed_cb = callback;

    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << LIGHT_SENSOR_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    ESP_ERROR_CHECK(gpio_config(&io_conf));

    xTaskCreate(
        read_light,
        "light",
        2048,
        NULL,
        5,
        NULL
    );
}

bool is_light_low(void)
{
    return light_level_low;
}