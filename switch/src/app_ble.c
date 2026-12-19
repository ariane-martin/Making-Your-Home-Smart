
#include "app_ble.h"

#include "esp_log.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "nvs.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_gap_ble_api.h"
#include "esp_ble_mesh_defs.h"
#include "esp_ble_mesh_common_api.h"
#include "esp_ble_mesh_networking_api.h"
#include "esp_ble_mesh_provisioning_api.h"
#include "esp_ble_mesh_config_model_api.h"
#include "esp_ble_mesh_generic_model_api.h"
#include "esp_ble_mesh_local_data_operation_api.h"

#define TAG "app.ble"
#define CID_ESP 0x02E5

// TEMPORARY: One-time Switch Mesh reset
#define RESET_SWITCH_MESH_ONCE 1

static app_ble_cb_t cbs;

static uint8_t dev_uuid[16] = {0xdd, 0xdd};

static esp_ble_mesh_client_t onoff_client;

static esp_ble_mesh_cfg_srv_t config_server = {
    .relay = ESP_BLE_MESH_RELAY_DISABLED,
    .beacon = ESP_BLE_MESH_BEACON_ENABLED,
    .friend_state = ESP_BLE_MESH_FRIEND_NOT_SUPPORTED,
    .gatt_proxy = ESP_BLE_MESH_GATT_PROXY_ENABLED,
    .default_ttl = 7,
    .net_transmit = ESP_BLE_MESH_TRANSMIT(2, 20),
    .relay_retransmit = ESP_BLE_MESH_TRANSMIT(2, 20),
};

ESP_BLE_MESH_MODEL_PUB_DEFINE(onoff_pub_0, 2 + 3, ROLE_NODE);

static esp_ble_mesh_gen_onoff_srv_t onoff_server_0 = {
    .rsp_ctrl.get_auto_rsp = ESP_BLE_MESH_SERVER_AUTO_RSP,
    .rsp_ctrl.set_auto_rsp = ESP_BLE_MESH_SERVER_RSP_BY_APP,
    .rsp_ctrl.status_auto_rsp = ESP_BLE_MESH_SERVER_AUTO_RSP,
};

ESP_BLE_MESH_MODEL_PUB_DEFINE(onoff_cli_pub, 2 + 1, ROLE_NODE);

static uint8_t test_ids[] = {0, 1, 2};

ESP_BLE_MESH_MODEL_PUB_DEFINE(health_pub_0, 10, ROLE_NODE);

static esp_ble_mesh_health_srv_t health_server = {
    .health_test = {
        .id_count = ARRAY_SIZE(test_ids),
        .test_ids = test_ids,
        .company_id = CID_ESP,
    },
};

static esp_ble_mesh_model_t root_models[] = {
    ESP_BLE_MESH_MODEL_CFG_SRV(&config_server),
    ESP_BLE_MESH_MODEL_GEN_ONOFF_SRV(&onoff_pub_0, &onoff_server_0),
    ESP_BLE_MESH_MODEL_GEN_ONOFF_CLI(&onoff_cli_pub, &onoff_client),
    ESP_BLE_MESH_MODEL_HEALTH_SRV(&health_server, &health_pub_0),
};

static esp_ble_mesh_elem_t elements[] = {
    ESP_BLE_MESH_ELEMENT(0, root_models, ESP_BLE_MESH_MODEL_NONE),
};

static esp_ble_mesh_comp_t composition = {
    .cid = CID_ESP,
    .elements = elements,
    .element_count = ARRAY_SIZE(elements),
};

static esp_ble_mesh_prov_t provision = {
    .uuid = dev_uuid,
    .output_size = 0,
    .output_actions = 0,
};

static void set_switch_state(bool onoff)
{
    esp_ble_mesh_gen_onoff_srv_t *srv = &onoff_server_0;

    cbs.sw_set(onoff);
    srv->state.onoff = onoff;
}

static void generic_server_cb(
    esp_ble_mesh_generic_server_cb_event_t event,
    esp_ble_mesh_generic_server_cb_param_t *param)
{
    esp_ble_mesh_model_t *model = &root_models[1];
    esp_ble_mesh_gen_onoff_srv_t *srv = &onoff_server_0;
    esp_ble_mesh_msg_ctx_t *ctx = &param->ctx;

    switch (event)
    {
    case ESP_BLE_MESH_GENERIC_SERVER_STATE_CHANGE_EVT:
    case ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT:

        if (param->ctx.recv_op == ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET ||
            param->ctx.recv_op == ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET_UNACK)
        {
            bool sw_state =
                event == ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT
                    ? param->value.set.onoff.onoff
                    : param->value.state_change.onoff_set.onoff;

            set_switch_state(sw_state);

            if (ctx->recv_op == ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET)
            {
                esp_ble_mesh_server_model_send_msg(
                    model,
                    ctx,
                    ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_STATUS,
                    sizeof(srv->state.onoff),
                    &srv->state.onoff);
            }

            esp_ble_mesh_model_publish(
                model,
                ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_STATUS,
                sizeof(srv->state.onoff),
                &srv->state.onoff,
                ROLE_NODE);
        }
        break;

    default:
        ESP_LOGW(TAG, "unexpected event (%d)", event);
        break;
    }
}

static void generic_client_cb(
    esp_ble_mesh_generic_client_cb_event_t event,
    esp_ble_mesh_generic_client_cb_param_t *param)
{
    switch (event)
    {
    case ESP_BLE_MESH_GENERIC_CLIENT_PUBLISH_EVT:

        ESP_LOGI(
            TAG,
            "sensor state changed (%d)",
            param->status_cb.onoff_status.present_onoff);

        set_switch_state(
            param->status_cb.onoff_status.present_onoff);

        break;

    default:
        break;
    }
}

// Returns true only when the one-time reset has not yet been performed.
static bool should_reset_switch_mesh(void)
{
    nvs_handle_t handle;
    esp_err_t err;
    uint8_t reset_done = 0;

    err = nvs_open("sw_mesh_reset", NVS_READWRITE, &handle);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Cannot open reset flag: %s",
                 esp_err_to_name(err));
        return false;
    }

    err = nvs_get_u8(handle, "done", &reset_done);

    if (err == ESP_ERR_NVS_NOT_FOUND)
    {
        reset_done = 0;
    }
    else if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Cannot read reset flag: %s",
                 esp_err_to_name(err));
        nvs_close(handle);
        return false;
    }

    if (reset_done == 0)
    {
        err = nvs_set_u8(handle, "done", 1);

        if (err == ESP_OK)
        {
            err = nvs_commit(handle);
        }

        nvs_close(handle);

        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Cannot save reset flag: %s",
                     esp_err_to_name(err));
            return false;
        }

        return true;
    }

    nvs_close(handle);
    return false;
}

void init_ble(app_ble_cb_t callbacks)
{
    cbs = callbacks;

    appble_attn_cbs_t attn_cbs = {
        cbs.attn_on,
        cbs.attn_off
    };

    appble_set_attn_cbs(attn_cbs);

    esp_err_t nvs_err = nvs_flash_init();

    if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES ||
        nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_LOGE(TAG, "NVS initialization requires recovery.");
        ESP_LOGE(TAG, "Stopping to protect stored settings.");
        return;
    }
    else if (nvs_err != ESP_OK)
    {
        ESP_LOGE(TAG, "NVS initialization failed: %s",
                 esp_err_to_name(nvs_err));
        return;
    }

    if (appble_bt_init() != ESP_OK)
    {
        ESP_LOGE(TAG, "bluetooth_init failed");
        return;
    }

    appble_get_dev_uuid(dev_uuid);

    esp_ble_mesh_register_prov_callback(
        appble_provisioning_handler);

    esp_ble_mesh_register_config_server_callback(
        appble_config_handler);

    esp_ble_mesh_register_health_server_callback(
        appble_health_evt_handler);

    esp_ble_mesh_register_generic_server_callback(
        generic_server_cb);

    esp_ble_mesh_register_generic_client_callback(
        generic_client_cb);

    if (esp_ble_mesh_init(&provision, &composition) != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to initialize mesh stack");
        return;
    }

#if RESET_SWITCH_MESH_ONCE

    if (should_reset_switch_mesh())
    {
        ESP_LOGW(TAG, "RESETTING SWITCH MESH CONFIGURATION...");

        esp_ble_mesh_node_local_reset();

        vTaskDelay(pdMS_TO_TICKS(2000));

        esp_restart();
        return;
    }

#endif

    if (esp_ble_mesh_node_prov_enable(
            ESP_BLE_MESH_PROV_ADV |
            ESP_BLE_MESH_PROV_GATT) != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to enable mesh node");
        return;
    }

    ESP_LOGI(TAG, "Switch BLE Mesh initialized successfully");
    ESP_LOGI(TAG, "Switch provisioning enabled");
}
