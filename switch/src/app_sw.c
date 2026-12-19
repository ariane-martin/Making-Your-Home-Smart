
#include "app_sw.h"
#include "app_ledattn.h"

#include <stddef.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

static bool m_status = false;

/* Control both the relay and its status LED */
void switch_set(bool status)
{
    gpio_set_level(RELAY_PIN, status ? 1 : 0);

    m_status = status;

    /* LED follows the relay state */
    appled_set(status);
}

bool switch_get(void)
{
    return m_status;
}

/* Read the physical push button */
static void button_task(void *arg)
{
    /* Button is active LOW because it connects to GND */
    int stable_state = gpio_get_level(BUTTON_PIN);
    int previous_reading = stable_state;
    int debounce_count = 0;

    while (1)
    {
        int reading = gpio_get_level(BUTTON_PIN);

        if (reading != previous_reading)
        {
            previous_reading = reading;
            debounce_count = 0;
        }
        else if (reading != stable_state)
        {
            debounce_count++;

            /* 3 consecutive readings = approximately 60 ms */
            if (debounce_count >= 3)
            {
                stable_state = reading;
                debounce_count = 0;

                /* Toggle only when button is pressed */
                if (stable_state == 0)
                {
                    switch_set(!switch_get());
                }
            }
        }
        else
        {
            debounce_count = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void init_hw(void)
{
    m_status = false;

    /* Configure relay output */
    gpio_config_t relay_conf = {0};

    relay_conf.mode = GPIO_MODE_OUTPUT;
    relay_conf.pin_bit_mask = (1ULL << RELAY_PIN);
    relay_conf.intr_type = GPIO_INTR_DISABLE;
    relay_conf.pull_down_en = GPIO_PULLDOWN_ENABLE;
    relay_conf.pull_up_en = GPIO_PULLUP_DISABLE;

    gpio_config(&relay_conf);
    gpio_set_level(RELAY_PIN, 0);

    /* Configure button input */
    gpio_config_t button_conf = {0};

    button_conf.mode = GPIO_MODE_INPUT;
    button_conf.pin_bit_mask = (1ULL << BUTTON_PIN);
    button_conf.intr_type = GPIO_INTR_DISABLE;
    button_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    button_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;

    gpio_config(&button_conf);

    /* Start button monitoring task */
    xTaskCreate(
        button_task,
        "button_task",
        2048,
        NULL,
        5,
        NULL
    );
}
