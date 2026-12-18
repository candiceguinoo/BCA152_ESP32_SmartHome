
#ifndef MOCK_ESP_BLE_MESH_DEFS_H
#define MOCK_ESP_BLE_MESH_DEFS_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "esp_err.h"

#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))

#define ROLE_NODE 0
#define ESP_BLE_MESH_KEY_PRIMARY 0
#define ESP_BLE_MESH_MODEL_OP_GEN_ONOFF_SET_UNACK 0x8203

#define ESP_BLE_MESH_RELAY_DISABLED 0
#define ESP_BLE_MESH_BEACON_ENABLED 1
#define ESP_BLE_MESH_FRIEND_NOT_SUPPORTED 0
#define ESP_BLE_MESH_GATT_PROXY_ENABLED 1

#define ESP_BLE_MESH_TRANSMIT(count, interval) 0
#define ESP_BLE_MESH_MODEL_NONE NULL

#define ESP_BLE_MESH_MODEL_PUB_DEFINE(name, size, role) \
    static int name

#define ESP_BLE_MESH_MODEL_CFG_SRV(config) {0}
#define ESP_BLE_MESH_MODEL_GEN_ONOFF_CLI(pub, client) {0}
#define ESP_BLE_MESH_MODEL_HEALTH_SRV(server, pub) {0}
#define ESP_BLE_MESH_ELEMENT(location, models, vnd_models) {0}

#define ESP_BLE_MESH_PROV_ADV 0x01
#define ESP_BLE_MESH_PROV_GATT 0x02

typedef struct {
    int relay;
    int beacon;
    int friend_state;
    int gatt_proxy;
    int default_ttl;
    int net_transmit;
    int relay_retransmit;
} esp_ble_mesh_cfg_srv_t;

typedef struct {
    struct {
        uint8_t id_count;
        uint8_t *test_ids;
        uint16_t company_id;
    } health_test;
} esp_ble_mesh_health_srv_t;

typedef struct {
    void *model;
} esp_ble_mesh_client_t;

typedef struct {
    uint8_t *uuid;
    uint8_t output_size;
    uint16_t output_actions;
} esp_ble_mesh_prov_t;

typedef struct {
    int dummy;
} esp_ble_mesh_model_t;

typedef struct {
    int dummy;
} esp_ble_mesh_elem_t;

typedef struct {
    uint16_t cid;
    esp_ble_mesh_elem_t *elements;
    uint8_t element_count;
} esp_ble_mesh_comp_t;

typedef struct {
    struct {
        bool op_en;
        uint8_t onoff;
        uint8_t tid;
    } onoff_set;
} esp_ble_mesh_generic_client_set_state_t;

typedef struct {
    struct {
        uint16_t net_idx;
        uint16_t app_idx;
        uint16_t addr;
        uint8_t send_ttl;
        bool send_rel;
    } ctx;

    uint32_t opcode;
    void *model;
    int msg_timeout;
    int msg_role;
} esp_ble_mesh_client_common_param_t;

typedef enum {
    ESP_BLE_MESH_GENERIC_CLIENT_TIMEOUT_EVT
} esp_ble_mesh_generic_client_cb_event_t;

typedef struct {
    int dummy;
} esp_ble_mesh_generic_client_cb_param_t;

typedef enum {
    ESP_BLE_MESH_NODE_PROV_COMPLETE_EVT,
    ESP_BLE_MESH_NODE_PROV_RESET_EVT
} esp_ble_mesh_prov_cb_event_t;

typedef struct {
    struct {
        uint16_t addr;
    } node_prov_complete;
} esp_ble_mesh_prov_cb_param_t;

typedef enum {
    ESP_BLE_MESH_CFG_SERVER_STATE_CHANGE_EVT
} esp_ble_mesh_cfg_server_cb_event_t;

typedef struct {
    struct {
        uint32_t recv_op;
    } ctx;
} esp_ble_mesh_cfg_server_cb_param_t;

typedef enum {
    ESP_BLE_MESH_HEALTH_SERVER_ATTENTION_ON_EVT,
    ESP_BLE_MESH_HEALTH_SERVER_ATTENTION_OFF_EVT
} esp_ble_mesh_health_server_cb_event_t;

typedef struct {
    int dummy;
} esp_ble_mesh_health_server_cb_param_t;

typedef void (*prov_cb_t)(
    esp_ble_mesh_prov_cb_event_t,
    esp_ble_mesh_prov_cb_param_t *);

typedef void (*cfg_cb_t)(
    esp_ble_mesh_cfg_server_cb_event_t,
    esp_ble_mesh_cfg_server_cb_param_t *);

typedef void (*health_cb_t)(
    esp_ble_mesh_health_server_cb_event_t,
    esp_ble_mesh_health_server_cb_param_t *);

typedef void (*generic_cb_t)(
    esp_ble_mesh_generic_client_cb_event_t,
    esp_ble_mesh_generic_client_cb_param_t *);

esp_err_t esp_ble_mesh_generic_client_set_state(
    esp_ble_mesh_client_common_param_t *,
    esp_ble_mesh_generic_client_set_state_t *);

esp_err_t esp_ble_mesh_register_prov_callback(prov_cb_t);
esp_err_t esp_ble_mesh_register_config_server_callback(cfg_cb_t);
esp_err_t esp_ble_mesh_register_health_server_callback(health_cb_t);
esp_err_t esp_ble_mesh_register_generic_client_callback(generic_cb_t);

esp_err_t esp_ble_mesh_init(
    esp_ble_mesh_prov_t *,
    esp_ble_mesh_comp_t *);

esp_err_t esp_ble_mesh_node_prov_enable(uint8_t);

#endif
