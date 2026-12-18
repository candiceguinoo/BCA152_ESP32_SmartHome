
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "unity.h"
#include "app_ble.h"
#include "esp_ble_mesh_defs.h"
#include "nvs_flash.h"

#include "../../src/app_ble.c"

/* Captured BLE values */
static int publish_calls;
static uint32_t captured_opcode;
static int captured_length;
static uint8_t captured_state;

static int send_message_calls;
static uint32_t captured_send_opcode;

/* Initialization mock results */
static int nvs_init_calls;
static int nvs_erase_calls;
static esp_err_t nvs_init_result;

static int bt_init_calls;
static esp_err_t bt_init_result;

static int uuid_calls;
static int callback_registration_calls;

static int mesh_init_calls;
static esp_err_t mesh_init_result;

static int provision_enable_calls;
static esp_err_t provision_enable_result;
static uint8_t captured_provision_flags;

/* Captured registered callback */
static generic_server_cb_t captured_generic_callback;

/* Attention callbacks */
static appble_attn_cbs_t captured_attention_callbacks;
static int attention_callback_calls;

/* Application helper mocks */
void appble_set_attn_cbs(appble_attn_cbs_t cbs)
{
    captured_attention_callbacks = cbs;
    attention_callback_calls++;
}

esp_err_t appble_bt_init(void)
{
    bt_init_calls++;
    return bt_init_result;
}

void appble_get_dev_uuid(uint8_t *uuid)
{
    uuid_calls++;

    if (uuid != NULL)
    {
        uuid[0] = 0xDD;
        uuid[1] = 0xDD;
    }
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

/* NVS mocks */
esp_err_t nvs_flash_init(void)
{
    nvs_init_calls++;
    return nvs_init_result;
}

esp_err_t nvs_flash_erase(void)
{
    nvs_erase_calls++;
    return ESP_OK;
}

/* BLE Mesh callback registration mocks */
esp_err_t esp_ble_mesh_register_prov_callback(prov_cb_t callback)
{
    (void)callback;
    callback_registration_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_config_server_callback(cfg_cb_t callback)
{
    (void)callback;
    callback_registration_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_generic_server_callback(
    generic_server_cb_t callback)
{
    captured_generic_callback = callback;
    callback_registration_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_health_server_callback(health_cb_t callback)
{
    (void)callback;
    callback_registration_calls++;
    return ESP_OK;
}

/* BLE Mesh initialization mock */
esp_err_t esp_ble_mesh_init(
    esp_ble_mesh_prov_t *provision,
    esp_ble_mesh_comp_t *composition)
{
    (void)provision;
    (void)composition;

    mesh_init_calls++;
    return mesh_init_result;
}

/* Provisioning mock */
esp_err_t esp_ble_mesh_node_prov_enable(uint8_t flags)
{
    provision_enable_calls++;
    captured_provision_flags = flags;

    return provision_enable_result;
}

/* BLE publish mock */
esp_err_t esp_ble_mesh_model_publish(
    esp_ble_mesh_model_t *model,
    uint32_t opcode,
    int length,
    void *data,
    int role)
{
    (void)model;
    (void)role;

    publish_calls++;
    captured_opcode = opcode;
    captured_length = length;

    if (data != NULL)
    {
        captured_state = *(uint8_t *)data;
    }

    return ESP_OK;
}

/* BLE server response mock */
esp_err_t esp_ble_mesh_server_model_send_msg(
    esp_ble_mesh_model_t *model,
    esp_ble_mesh_msg_ctx_t *ctx,
    uint32_t opcode,
    int length,
    void *data)
{
    (void)model;
    (void)ctx;
    (void)length;
    (void)data;

    send_message_calls++;
    captured_send_opcode = opcode;

    return ESP_OK;
}

/* Reset mocks */
static void reset_mocks(void)
{
    publish_calls = 0;
    captured_opcode = 0;
    captured_length = 0;
    captured_state = 0;

    send_message_calls = 0;
    captured_send_opcode = 0;

    nvs_init_calls = 0;
    nvs_erase_calls = 0;
    nvs_init_result = ESP_OK;

    bt_init_calls = 0;
    bt_init_result = ESP_OK;

    uuid_calls = 0;
    callback_registration_calls = 0;

    mesh_init_calls = 0;
    mesh_init_result = ESP_OK;

    provision_enable_calls = 0;
    provision_enable_result = ESP_OK;
    captured_provision_flags = 0;

    captured_generic_callback = NULL;

    captured_attention_callbacks = (appble_attn_cbs_t){0};
    attention_callback_calls = 0;
}

void setUp(void)
{
    reset_mocks();
}

void tearDown(void)
{
}

/* Test 1: Publish ON state */
void test_ble_update_state_on(void)
{
    appble_update_state(true);

    TEST_ASSERT_EQUAL_INT(1, publish_calls);
    TEST_ASSERT_EQUAL_UINT32(
        ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_STATUS,
        captured_opcode);
    TEST_ASSERT_EQUAL_UINT8(1, captured_state);
    TEST_ASSERT_EQUAL_INT(sizeof(uint8_t), captured_length);
}

/* Test 2: Publish OFF state */
void test_ble_update_state_off(void)
{
    appble_update_state(false);

    TEST_ASSERT_EQUAL_INT(1, publish_calls);
    TEST_ASSERT_EQUAL_UINT8(0, captured_state);
}

/* Test 3: BLE initialization success */
void test_ble_initialization_success(void)
{
    appble_attn_cbs_t callbacks = {0};

    init_ble(callbacks);

    TEST_ASSERT_EQUAL_INT(1, nvs_init_calls);
    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);
    TEST_ASSERT_EQUAL_INT(1, uuid_calls);
    TEST_ASSERT_EQUAL_INT(4, callback_registration_calls);
    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(1, provision_enable_calls);

    TEST_ASSERT_EQUAL_INT(
        ESP_BLE_MESH_PROV_ADV | ESP_BLE_MESH_PROV_GATT,
        captured_provision_flags);
}

/* Test 4: Stop if Bluetooth initialization fails */
void test_ble_stops_when_bluetooth_initialization_fails(void)
{
    bt_init_result = ESP_FAIL;

    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);
    TEST_ASSERT_EQUAL_INT(0, uuid_calls);
    TEST_ASSERT_EQUAL_INT(0, callback_registration_calls);
    TEST_ASSERT_EQUAL_INT(0, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(0, provision_enable_calls);
}

/* Test 5: Stop if mesh initialization fails */
void test_ble_stops_when_mesh_initialization_fails(void)
{
    mesh_init_result = ESP_FAIL;

    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(0, provision_enable_calls);
}

/* Test 6: Handle provisioning enable failure */
void test_ble_handles_provisioning_enable_failure(void)
{
    provision_enable_result = ESP_FAIL;

    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(1, provision_enable_calls);
}

/* Test 7: Retry NVS initialization after no-free-pages error */
void test_ble_retries_nvs_after_no_free_pages(void)
{
    nvs_init_result = ESP_ERR_NVS_NO_FREE_PAGES;

    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_EQUAL_INT(2, nvs_init_calls);
    TEST_ASSERT_EQUAL_INT(1, nvs_erase_calls);
    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);
}

/* Test 8: Register generic server callback */
void test_ble_registers_generic_server_callback(void)
{
    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_NOT_NULL(captured_generic_callback);
}

/* Test 9: Acknowledged SET sends status response */
void test_ble_acknowledged_set_sends_status(void)
{
    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_NOT_NULL(captured_generic_callback);

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET;

    captured_generic_callback(
        ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT,
        &param);

    TEST_ASSERT_EQUAL_INT(1, send_message_calls);
    TEST_ASSERT_EQUAL_UINT32(
        ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_STATUS,
        captured_send_opcode);
}

/* Test 10: Unacknowledged SET does not send status response */
void test_ble_unacknowledged_set_does_not_send_status(void)
{
    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_NOT_NULL(captured_generic_callback);

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET_UNACK;

    captured_generic_callback(
        ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT,
        &param);

    TEST_ASSERT_EQUAL_INT(0, send_message_calls);
}

/* Test 11: Ignore unrelated generic server events */
void test_ble_ignores_unrelated_server_event(void)
{
    init_ble((appble_attn_cbs_t){0});

    esp_ble_mesh_generic_server_cb_param_t param = {0};
    param.ctx.recv_op = 0x1234;

    captured_generic_callback(
        ESP_BLE_MESH_GENERIC_SERVER_RECV_SET_MSG_EVT,
        &param);

    TEST_ASSERT_EQUAL_INT(0, send_message_calls);
}

/* Test runner */
int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_ble_update_state_on);
    RUN_TEST(test_ble_update_state_off);
    RUN_TEST(test_ble_initialization_success);
    RUN_TEST(test_ble_stops_when_bluetooth_initialization_fails);
    RUN_TEST(test_ble_stops_when_mesh_initialization_fails);
    RUN_TEST(test_ble_handles_provisioning_enable_failure);
    RUN_TEST(test_ble_retries_nvs_after_no_free_pages);
    RUN_TEST(test_ble_registers_generic_server_callback);
    RUN_TEST(test_ble_acknowledged_set_sends_status);
    RUN_TEST(test_ble_unacknowledged_set_does_not_send_status);
    RUN_TEST(test_ble_ignores_unrelated_server_event);

    return UNITY_END();
}
