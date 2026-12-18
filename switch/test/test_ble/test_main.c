#include <string.h>
#include "unity.h"

#include "../../src/app_ble.c"

/* Mock call counters and return values */
static int nvs_init_calls;
static int nvs_erase_calls;
static esp_err_t nvs_first_result;
static esp_err_t nvs_second_result;

static int bt_init_calls;
static esp_err_t bt_init_result;

static int mesh_init_calls;
static esp_err_t mesh_init_result;

static int provision_enable_calls;
static esp_err_t provision_enable_result;
static uint8_t provision_enable_flags;

static int prov_register_calls;
static int config_register_calls;
static int health_register_calls;
static int server_register_calls;
static int client_register_calls;

static int publish_calls;
static int send_calls;
static uint8_t published_state;
static uint8_t sent_state;

static int attention_setup_calls;
static appble_attn_cbs_t captured_attention_callbacks;

static bool callback_switch_state;
static int switch_set_calls;

static generic_server_cb_t captured_server_callback;
static generic_client_cb_t captured_client_callback;

static void mock_switch_set(bool state)
{
    callback_switch_state = state;
    switch_set_calls++;
}

static bool mock_switch_get(void)
{
    return callback_switch_state;
}

static void mock_attention_on(void) {}
static void mock_attention_off(void) {}

void appble_set_attn_cbs(appble_attn_cbs_t callbacks)
{
    attention_setup_calls++;
    captured_attention_callbacks = callbacks;
}

esp_err_t appble_bt_init(void)
{
    bt_init_calls++;
    return bt_init_result;
}

void appble_get_dev_uuid(uint8_t *uuid)
{
    uuid[0] = 0xAA;
    uuid[1] = 0xBB;
}

void appble_provisioning_handler(
    esp_ble_mesh_prov_cb_event_t event,
    esp_ble_mesh_prov_cb_param_t *param)
{
    (void)event;
    (void)param;
}

void appble_config_handler(
    esp_ble_mesh_cfg_server_cb_event_t event,
    esp_ble_mesh_cfg_server_cb_param_t *param)
{
    (void)event;
    (void)param;
}

void appble_health_evt_handler(
    esp_ble_mesh_health_server_cb_event_t event,
    esp_ble_mesh_health_server_cb_param_t *param)
{
    (void)event;
    (void)param;
}

esp_err_t nvs_flash_init(void)
{
    nvs_init_calls++;
    return nvs_init_calls == 1 ? nvs_first_result : nvs_second_result;
}

esp_err_t nvs_flash_erase(void)
{
    nvs_erase_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_prov_callback(prov_cb_t callback)
{
    (void)callback;
    prov_register_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_config_server_callback(cfg_cb_t callback)
{
    (void)callback;
    config_register_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_health_server_callback(health_cb_t callback)
{
    (void)callback;
    health_register_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_generic_server_callback(
    generic_server_cb_t callback)
{
    server_register_calls++;
    captured_server_callback = callback;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_generic_client_callback(
    generic_client_cb_t callback)
{
    client_register_calls++;
    captured_client_callback = callback;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_init(
    esp_ble_mesh_prov_t *provision,
    esp_ble_mesh_comp_t *composition)
{
    (void)provision;
    (void)composition;
    mesh_init_calls++;
    return mesh_init_result;
}

esp_err_t esp_ble_mesh_node_prov_enable(uint8_t flags)
{
    provision_enable_calls++;
    provision_enable_flags = flags;
    return provision_enable_result;
}

esp_err_t esp_ble_mesh_model_publish(
    esp_ble_mesh_model_t *model,
    uint32_t opcode,
    int length,
    void *data,
    int role)
{
    (void)model;
    (void)opcode;
    (void)length;
    (void)role;
    publish_calls++;
    published_state = *(uint8_t *)data;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_server_model_send_msg(
    esp_ble_mesh_model_t *model,
    esp_ble_mesh_msg_ctx_t *ctx,
    uint32_t opcode,
    int length,
    void *data)
{
    (void)model;
    (void)ctx;
    (void)opcode;
    (void)length;
    send_calls++;
    sent_state = *(uint8_t *)data;
    return ESP_OK;
}

static app_ble_cb_t make_callbacks(void)
{
    app_ble_cb_t callbacks = {
        .sw_set = mock_switch_set,
        .sw_get = mock_switch_get,
        .attn_on = mock_attention_on,
        .attn_off = mock_attention_off
    };
    return callbacks;
}

void setUp(void)
{
    nvs_init_calls = 0;
    nvs_erase_calls = 0;
    nvs_first_result = ESP_OK;
    nvs_second_result = ESP_OK;

    bt_init_calls = 0;
    bt_init_result = ESP_OK;

    mesh_init_calls = 0;
    mesh_init_result = ESP_OK;

    provision_enable_calls = 0;
    provision_enable_result = ESP_OK;
    provision_enable_flags = 0;

    prov_register_calls = 0;
    config_register_calls = 0;
    health_register_calls = 0;
    server_register_calls = 0;
    client_register_calls = 0;

    publish_calls = 0;
    send_calls = 0;
    published_state = 0;
    sent_state = 0;

    attention_setup_calls = 0;
    memset(&captured_attention_callbacks, 0,
           sizeof(captured_attention_callbacks));

    callback_switch_state = false;
    switch_set_calls = 0;

    captured_server_callback = NULL;
    captured_client_callback = NULL;
}

void tearDown(void) {}

void test_init_ble_registers_all_callbacks(void)
{
    init_ble(make_callbacks());

    TEST_ASSERT_EQUAL_INT(1, attention_setup_calls);
    TEST_ASSERT_EQUAL_INT(1, nvs_init_calls);
    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);

    TEST_ASSERT_EQUAL_INT(1, prov_register_calls);
    TEST_ASSERT_EQUAL_INT(1, config_register_calls);
    TEST_ASSERT_EQUAL_INT(1, health_register_calls);
    TEST_ASSERT_EQUAL_INT(1, server_register_calls);
    TEST_ASSERT_EQUAL_INT(1, client_register_calls);

    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(1, provision_enable_calls);
    TEST_ASSERT_EQUAL_UINT8(
        ESP_BLE_MESH_PROV_ADV | ESP_BLE_MESH_PROV_GATT,
        provision_enable_flags);
}

void test_init_ble_stores_attention_callbacks(void)
{
    app_ble_cb_t callbacks = make_callbacks();

    init_ble(callbacks);

    TEST_ASSERT_EQUAL_PTR(
        mock_attention_on, captured_attention_callbacks.attn_on);
    TEST_ASSERT_EQUAL_PTR(
        mock_attention_off, captured_attention_callbacks.attn_off);
}

void test_init_ble_stops_when_bluetooth_init_fails(void)
{
    bt_init_result = ESP_FAIL;

    init_ble(make_callbacks());

    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);
    TEST_ASSERT_EQUAL_INT(0, prov_register_calls);
    TEST_ASSERT_EQUAL_INT(0, server_register_calls);
    TEST_ASSERT_EQUAL_INT(0, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(0, provision_enable_calls);
}

void test_init_ble_stops_when_mesh_init_fails(void)
{
    mesh_init_result = ESP_FAIL;

    init_ble(make_callbacks());

    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(0, provision_enable_calls);
}

void test_init_ble_does_not_enable_provisioning_when_enable_fails(void)
{
    provision_enable_result = ESP_FAIL;

    init_ble(make_callbacks());

    TEST_ASSERT_EQUAL_INT(1, provision_enable_calls);
    TEST_ASSERT_EQUAL_UINT8(
        ESP_BLE_MESH_PROV_ADV | ESP_BLE_MESH_PROV_GATT,
        provision_enable_flags);
}

void test_init_ble_erases_nvs_and_retries_initialization(void)
{
    nvs_first_result = ESP_ERR_NVS_NO_FREE_PAGES;
    nvs_second_result = ESP_OK;

    init_ble(make_callbacks());

    TEST_ASSERT_EQUAL_INT(2, nvs_init_calls);
    TEST_ASSERT_EQUAL_INT(1, nvs_erase_calls);
    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);
}

void test_server_callback_acknowledged_on_command(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET;
    param.value.set.onoff.onoff = 1;

    captured_server_callback(
        ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT, &param);

    TEST_ASSERT_EQUAL_INT(1, switch_set_calls);
    TEST_ASSERT_TRUE(callback_switch_state);
    TEST_ASSERT_EQUAL_INT(1, send_calls);
    TEST_ASSERT_EQUAL_UINT8(1, sent_state);
    TEST_ASSERT_EQUAL_INT(1, publish_calls);
    TEST_ASSERT_EQUAL_UINT8(1, published_state);
}

void test_server_callback_unacknowledged_off_command(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET_UNACK;
    param.value.set.onoff.onoff = 0;

    captured_server_callback(
        ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT, &param);

    TEST_ASSERT_EQUAL_INT(1, switch_set_calls);
    TEST_ASSERT_FALSE(callback_switch_state);
    TEST_ASSERT_EQUAL_INT(0, send_calls);
    TEST_ASSERT_EQUAL_INT(1, publish_calls);
    TEST_ASSERT_EQUAL_UINT8(0, published_state);
}

void test_server_callback_state_change_event(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET;
    param.value.state_change.onoff_set.onoff = 1;

    captured_server_callback(
        ESP_BLE_MESH_GENERIC_SERVER_STATE_CHANGE_EVT, &param);

    TEST_ASSERT_EQUAL_INT(1, switch_set_calls);
    TEST_ASSERT_TRUE(callback_switch_state);
    TEST_ASSERT_EQUAL_INT(1, send_calls);
    TEST_ASSERT_EQUAL_INT(1, publish_calls);
}

void test_server_callback_ignores_unrelated_opcode(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = 0x1234;
    param.value.set.onoff.onoff = 1;

    captured_server_callback(
        ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT, &param);

    TEST_ASSERT_EQUAL_INT(0, switch_set_calls);
    TEST_ASSERT_EQUAL_INT(0, send_calls);
    TEST_ASSERT_EQUAL_INT(0, publish_calls);
}

void test_server_callback_ignores_unrelated_event(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET;
    param.value.set.onoff.onoff = 1;

    captured_server_callback(
        ESP_BLE_MESH_GENERIC_SERVER_OTHER_EVT, &param);

    TEST_ASSERT_EQUAL_INT(0, switch_set_calls);
    TEST_ASSERT_EQUAL_INT(0, publish_calls);
}

void test_client_callback_published_on_status(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_client_cb_param_t param = {0};
    param.status_cb.onoff_status.present_onoff = 1;

    captured_client_callback(
        ESP_BLE_MESH_GENERIC_CLIENT_PUBLISH_EVT, &param);

    TEST_ASSERT_EQUAL_INT(1, switch_set_calls);
    TEST_ASSERT_TRUE(callback_switch_state);
}

void test_client_callback_published_off_status(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_client_cb_param_t param = {0};
    param.status_cb.onoff_status.present_onoff = 0;

    captured_client_callback(
        ESP_BLE_MESH_GENERIC_CLIENT_PUBLISH_EVT, &param);

    TEST_ASSERT_EQUAL_INT(1, switch_set_calls);
    TEST_ASSERT_FALSE(callback_switch_state);
}

void test_client_callback_ignores_unrelated_event(void)
{
    init_ble(make_callbacks());

    esp_ble_mesh_generic_client_cb_param_t param = {0};
    param.status_cb.onoff_status.present_onoff = 1;

    captured_client_callback(
        ESP_BLE_MESH_GENERIC_CLIENT_OTHER_EVT, &param);

    TEST_ASSERT_EQUAL_INT(0, switch_set_calls);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_init_ble_registers_all_callbacks);
    RUN_TEST(test_init_ble_stores_attention_callbacks);
    RUN_TEST(test_init_ble_stops_when_bluetooth_init_fails);
    RUN_TEST(test_init_ble_stops_when_mesh_init_fails);
    RUN_TEST(test_init_ble_does_not_enable_provisioning_when_enable_fails);
    RUN_TEST(test_init_ble_erases_nvs_and_retries_initialization);

    RUN_TEST(test_server_callback_acknowledged_on_command);
    RUN_TEST(test_server_callback_unacknowledged_off_command);
    RUN_TEST(test_server_callback_state_change_event);
    RUN_TEST(test_server_callback_ignores_unrelated_opcode);
    RUN_TEST(test_server_callback_ignores_unrelated_event);

    RUN_TEST(test_client_callback_published_on_status);
    RUN_TEST(test_client_callback_published_off_status);
    RUN_TEST(test_client_callback_ignores_unrelated_event);

    return UNITY_END();
}
