
#include <stdint.h>
#include <stdbool.h>

#include "unity.h"
#include "esp_ble_mesh_defs.h"
#include "app_ble.h"

#include "app_ble.c"

/* Captured mock values */
static esp_ble_mesh_client_common_param_t captured_common;
static esp_ble_mesh_generic_client_set_state_t captured_set;

static int set_state_calls;
static esp_err_t set_state_result = ESP_OK;

static int bt_init_calls;
static esp_err_t bt_init_result = ESP_OK;

static int mesh_init_calls;
static esp_err_t mesh_init_result = ESP_OK;

static int provision_enable_calls;
static esp_err_t provision_enable_result = ESP_OK;
static uint8_t captured_provision_flags;

static int uuid_calls;
static int callback_registration_calls;
static int attention_callback_calls;

static appble_attn_cbs_t captured_attention_callbacks;

/* Mock application functions */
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

/* Mock BLE Mesh functions */
esp_err_t esp_ble_mesh_generic_client_set_state(
    esp_ble_mesh_client_common_param_t *common,
    esp_ble_mesh_generic_client_set_state_t *set)
{
    captured_common = *common;
    captured_set = *set;
    set_state_calls++;

    return set_state_result;
}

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

esp_err_t esp_ble_mesh_register_health_server_callback(health_cb_t callback)
{
    (void)callback;
    callback_registration_calls++;
    return ESP_OK;
}

esp_err_t esp_ble_mesh_register_generic_client_callback(generic_cb_t callback)
{
    (void)callback;
    callback_registration_calls++;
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
    captured_provision_flags = flags;

    return provision_enable_result;
}

/* Reset mocks */
static void reset_mocks(void)
{
    captured_common = (esp_ble_mesh_client_common_param_t){0};
    captured_set = (esp_ble_mesh_generic_client_set_state_t){0};

    set_state_calls = 0;
    set_state_result = ESP_OK;

    bt_init_calls = 0;
    bt_init_result = ESP_OK;

    mesh_init_calls = 0;
    mesh_init_result = ESP_OK;

    provision_enable_calls = 0;
    provision_enable_result = ESP_OK;
    captured_provision_flags = 0;

    uuid_calls = 0;
    callback_registration_calls = 0;
    attention_callback_calls = 0;

    captured_attention_callbacks = (appble_attn_cbs_t){0};
}

void setUp(void)
{
    reset_mocks();
}

void tearDown(void)
{
}

/* Switch tests */
void test_ble_switch_on(void)
{
    appble_set_switch(true);

    TEST_ASSERT_EQUAL_INT(1, set_state_calls);
    TEST_ASSERT_TRUE(captured_set.onoff_set.onoff);
    TEST_ASSERT_FALSE(captured_set.onoff_set.op_en);
    TEST_ASSERT_EQUAL_INT(0, captured_set.onoff_set.tid);
}

void test_ble_switch_off(void)
{
    appble_set_switch(false);

    TEST_ASSERT_EQUAL_INT(1, set_state_calls);
    TEST_ASSERT_FALSE(captured_set.onoff_set.onoff);
}

void test_ble_switch_uses_expected_mesh_parameters(void)
{
    appble_set_switch(true);

    TEST_ASSERT_EQUAL_UINT32(
        ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET_UNACK,
        captured_common.opcode);

    TEST_ASSERT_EQUAL_INT(ESP_BLE_MESH_KEY_PRIMARY,
                          captured_common.ctx.net_idx);

    TEST_ASSERT_EQUAL_INT(0, captured_common.ctx.app_idx);
    TEST_ASSERT_EQUAL_INT(0xFFFF, captured_common.ctx.addr);
    TEST_ASSERT_EQUAL_INT(3, captured_common.ctx.send_ttl);
    TEST_ASSERT_FALSE(captured_common.ctx.send_rel);
    TEST_ASSERT_EQUAL_INT(0, captured_common.msg_timeout);
    TEST_ASSERT_EQUAL_INT(ROLE_NODE, captured_common.msg_role);
}

/* Initialization tests */
void test_ble_initialization_success(void)
{
    appble_attn_cbs_t callbacks = {0};

    init_ble(callbacks);

    TEST_ASSERT_EQUAL_INT(1, attention_callback_calls);
    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);
    TEST_ASSERT_EQUAL_INT(1, uuid_calls);
    TEST_ASSERT_EQUAL_INT(4, callback_registration_calls);
    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(1, provision_enable_calls);

    TEST_ASSERT_EQUAL_INT(
        ESP_BLE_MESH_PROV_ADV | ESP_BLE_MESH_PROV_GATT,
        captured_provision_flags);
}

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

void test_ble_stops_when_mesh_initialization_fails(void)
{
    mesh_init_result = ESP_FAIL;

    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_EQUAL_INT(1, bt_init_calls);
    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(0, provision_enable_calls);
}

void test_ble_handles_provisioning_enable_failure(void)
{
    provision_enable_result = ESP_FAIL;

    init_ble((appble_attn_cbs_t){0});

    TEST_ASSERT_EQUAL_INT(1, mesh_init_calls);
    TEST_ASSERT_EQUAL_INT(1, provision_enable_calls);
}

/* Callback registration test */
static int attention_on_calls;
static int attention_off_calls;

static void mock_attention_on(void)
{
    attention_on_calls++;
}

static void mock_attention_off(void)
{
    attention_off_calls++;
}

void test_ble_stores_attention_callbacks(void)
{
    appble_attn_cbs_t callbacks = {
        .attn_on = mock_attention_on,
        .attn_off = mock_attention_off
    };

    init_ble(callbacks);

    TEST_ASSERT_EQUAL_PTR(
        mock_attention_on,
        captured_attention_callbacks.attn_on);

    TEST_ASSERT_EQUAL_PTR(
        mock_attention_off,
        captured_attention_callbacks.attn_off);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_ble_switch_on);
    RUN_TEST(test_ble_switch_off);
    RUN_TEST(test_ble_switch_uses_expected_mesh_parameters);
    RUN_TEST(test_ble_initialization_success);
    RUN_TEST(test_ble_stops_when_bluetooth_initialization_fails);
    RUN_TEST(test_ble_stops_when_mesh_initialization_fails);
    RUN_TEST(test_ble_handles_provisioning_enable_failure);
    RUN_TEST(test_ble_stores_attention_callbacks);

    return UNITY_END();
}
