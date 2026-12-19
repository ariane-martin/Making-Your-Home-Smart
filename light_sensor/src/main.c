#include <stdio.h>
#include "esp_log.h"

#include "app_sensor.h"
#include "app_ble.h"
#include "app_ledattn.h"

#define TAG "sensor"

// Turn the local LED ON/OFF based on the LDR reading
static void on_light_changed(bool is_dark)
{
    appled_set(is_dark);
    appble_update_state(is_dark);
}

static void attn_on(void)
{
    appled_set(true);
}

static void attn_off(void)
{
    appled_set(false);
}

void app_main(void)
{
    ESP_LOGI(TAG, "Light Sensor Node Starting...");

    // Initialize the LED
    appled_init();

    // Initialize BLE Mesh callbacks
    appble_attn_cbs_t cbs = {
        .attn_on = attn_on,
        .attn_off = attn_off
    };

    init_ble(cbs);

    // Initialize LDR and register its callback
    init_hw(on_light_changed);

    ESP_LOGI(TAG, "Light Sensor Node Ready");
}
