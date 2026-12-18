
#include <string.h>
#include <stdint.h>
#include "unity.h"
#include "esp_mock.h"

/* Test-only Wi-Fi credentials. */
#define WIFI_SSID "test_network"
#define WIFI_PASS "test_password"

/* Include the actual application source without modifying it. */
#include "../../src/app_ip.c"

/* Captured event handlers registered by appip_connect_wifi(). */
static esp_event_handler_t wifi_handler;
static esp_event_handler_t ip_handler;

/* Mock call counters and captured values. */
static int nvs_init_calls;
static int nvs_erase_calls;
static int netif_init_calls;
static int event_loop_calls;
static int netif_create_calls;
static int wifi_init_calls;
static int wifi_set_ps_calls;
static int wifi_set_mode_calls;
static int wifi_set_config_calls;
static int wifi_start_calls;
static int wifi_connect_calls;
static int connected_calls;
static int failed_calls;

static esp_err_t mock_nvs_result;
static esp_err_t mock_connect_result;
static wifi_config_t captured_wifi_config;

/* Application callback counters. */
static void test_connected_callback(void)
{
    connected_calls++;
}

static void test_failed_callback(void)
{
    failed_calls++;
}

/* ESP-IDF function mocks. */
esp_err_t nvs_flash_init(void)
{
    nvs_init_calls++;
    return mock_nvs_result;
}

esp_err_t nvs_flash_erase(void)
{
    nvs_erase_calls++;
    return ESP_OK;
}

esp_err_t esp_netif_init(void)
{
    netif_init_calls++;
    return ESP_OK;
}

esp_netif_t *esp_netif_create_default_wifi_sta(void)
{
    netif_create_calls++;
    return NULL;
}

esp_err_t esp_event_loop_create_default(void)
{
    event_loop_calls++;
    return ESP_OK;
}

esp_err_t esp_event_handler_register(
    esp_event_base_t base,
    int32_t event_id,
    esp_event_handler_t handler,
    void *arg)
{
    (void)event_id;
    (void)arg;

    if (strcmp(base, WIFI_EVENT) == 0) {
        wifi_handler = handler;
    } else if (strcmp(base, IP_EVENT) == 0) {
        ip_handler = handler;
    }

    return ESP_OK;
}

esp_err_t esp_wifi_connect(void)
{
    wifi_connect_calls++;
    return mock_connect_result;
}

esp_err_t esp_wifi_init(const wifi_init_config_t *config)
{
    (void)config;
    wifi_init_calls++;
    return ESP_OK;
}

esp_err_t esp_wifi_set_ps(int mode)
{
    (void)mode;
    wifi_set_ps_calls++;
    return ESP_OK;
}

esp_err_t esp_wifi_set_mode(int mode)
{
    (void)mode;
    wifi_set_mode_calls++;
    return ESP_OK;
}

esp_err_t esp_wifi_set_config(int interface, const wifi_config_t *config)
{
    (void)interface;
    captured_wifi_config = *config;
    wifi_set_config_calls++;
    return ESP_OK;
}

esp_err_t esp_wifi_start(void)
{
    wifi_start_calls++;
    return ESP_OK;
}

const char *esp_err_to_name(esp_err_t error)
{
    (void)error;
    return "MOCK_ERROR";
}

/* Reset mock state before every test. */
void setUp(void)
{
    wifi_handler = NULL;
    ip_handler = NULL;

    nvs_init_calls = 0;
    nvs_erase_calls = 0;
    netif_init_calls = 0;
    event_loop_calls = 0;
    netif_create_calls = 0;
    wifi_init_calls = 0;
    wifi_set_ps_calls = 0;
    wifi_set_mode_calls = 0;
    wifi_set_config_calls = 0;
    wifi_start_calls = 0;
    wifi_connect_calls = 0;
    connected_calls = 0;
    failed_calls = 0;

    mock_nvs_result = ESP_OK;
    mock_connect_result = ESP_OK;

    memset(&captured_wifi_config, 0, sizeof(captured_wifi_config));

    retry_cnt = 0;
}

void tearDown(void)
{
}

/* Helper to initialize the Wi-Fi module with test callbacks. */
static void initialize_wifi(void)
{
    connect_wifi_params_t params = {
        .on_connected = test_connected_callback,
        .on_failed = test_failed_callback
    };

    appip_connect_wifi(params);
}

void test_wifi_initialization(void)
{
    initialize_wifi();

    TEST_ASSERT_EQUAL_INT(1, nvs_init_calls);
    TEST_ASSERT_EQUAL_INT(1, netif_init_calls);
    TEST_ASSERT_EQUAL_INT(1, event_loop_calls);
    TEST_ASSERT_EQUAL_INT(1, netif_create_calls);
    TEST_ASSERT_EQUAL_INT(1, wifi_init_calls);
    TEST_ASSERT_EQUAL_INT(1, wifi_set_ps_calls);
    TEST_ASSERT_EQUAL_INT(1, wifi_set_mode_calls);
    TEST_ASSERT_EQUAL_INT(1, wifi_set_config_calls);
    TEST_ASSERT_EQUAL_INT(1, wifi_start_calls);

    TEST_ASSERT_NOT_NULL(wifi_handler);
    TEST_ASSERT_NOT_NULL(ip_handler);
}

void test_wifi_station_start_connects(void)
{
    initialize_wifi();

    TEST_ASSERT_NOT_NULL(wifi_handler);

    wifi_handler(
        NULL,
        WIFI_EVENT,
        WIFI_EVENT_STA_START,
        NULL
    );

    TEST_ASSERT_EQUAL_INT(1, wifi_connect_calls);
}

void test_wifi_disconnection_retries(void)
{
    initialize_wifi();

    wifi_event_sta_disconnected_t event = {
        .reason = 1
    };

    wifi_handler(
        NULL,
        WIFI_EVENT,
        WIFI_EVENT_STA_DISCONNECTED,
        &event
    );

    TEST_ASSERT_EQUAL_INT(1, wifi_connect_calls);
    TEST_ASSERT_EQUAL_INT(0, failed_calls);
}

void test_wifi_gives_up_after_retry_limit(void)
{
    initialize_wifi();

    wifi_event_sta_disconnected_t event = {
        .reason = 1
    };

    for (int i = 0; i < 11; i++) {
        wifi_handler(
            NULL,
            WIFI_EVENT,
            WIFI_EVENT_STA_DISCONNECTED,
            &event
        );
    }

    TEST_ASSERT_EQUAL_INT(10, wifi_connect_calls);
    TEST_ASSERT_EQUAL_INT(1, failed_calls);
}

void test_wifi_got_ip_calls_connected_callback(void)
{
    initialize_wifi();

    ip_event_got_ip_t event = {0};

    event.ip_info.ip.addr[0] = 192;
    event.ip_info.ip.addr[1] = 168;
    event.ip_info.ip.addr[2] = 1;
    event.ip_info.ip.addr[3] = 100;

    ip_handler(
        NULL,
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &event
    );

    TEST_ASSERT_EQUAL_INT(1, connected_calls);
    TEST_ASSERT_EQUAL_INT(0, failed_calls);
    TEST_ASSERT_EQUAL_INT(0, retry_cnt);
}

void test_wifi_got_ip_resets_retry_counter(void)
{
    initialize_wifi();

    retry_cnt = 7;

    ip_event_got_ip_t event = {0};

    ip_handler(
        NULL,
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &event
    );

    TEST_ASSERT_EQUAL_INT(0, retry_cnt);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_wifi_initialization);
    RUN_TEST(test_wifi_station_start_connects);
    RUN_TEST(test_wifi_disconnection_retries);
    RUN_TEST(test_wifi_gives_up_after_retry_limit);
    RUN_TEST(test_wifi_got_ip_calls_connected_callback);
    RUN_TEST(test_wifi_got_ip_resets_retry_counter);

    return UNITY_END();
}
