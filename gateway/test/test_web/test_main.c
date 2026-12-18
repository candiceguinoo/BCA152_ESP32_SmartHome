
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>

#include "unity.h"
#include "esp_http_server.h"
#include "app_web.h"

#include "app_web.c"

/* Mock state */
static bool callback_state;
static int callback_count;

static char received_body[100];
static int receive_result;

static int response_error_status;
static int response_408_count;
static int response_chunk_count;
static int response_type_count;

static httpd_uri_t registered_routes[2];
static int registered_route_count;

static esp_err_t server_start_result;

/* Mock functions */
esp_err_t httpd_resp_set_type(httpd_req_t *req, const char *type)
{
    (void)req;
    TEST_ASSERT_EQUAL_STRING("text/html", type);
    response_type_count++;
    return ESP_OK;
}

esp_err_t httpd_resp_send_chunk(httpd_req_t *req, const char *buf, ssize_t len)
{
    (void)req;
    (void)buf;
    (void)len;
    response_chunk_count++;
    return ESP_OK;
}

esp_err_t httpd_resp_send_err(httpd_req_t *req, int status, const char *message)
{
    (void)req;
    (void)message;
    response_error_status = status;
    return ESP_OK;
}

esp_err_t httpd_resp_send_408(httpd_req_t *req)
{
    (void)req;
    response_408_count++;
    return ESP_OK;
}

int httpd_req_recv(httpd_req_t *req, char *buf, size_t buf_len)
{
    (void)req;

    if (receive_result > 0)
    {
        size_t copy_len = (size_t)receive_result;

        if (copy_len > buf_len)
        {
            copy_len = buf_len;
        }

        memcpy(buf, received_body, copy_len);
    }

    return receive_result;
}

esp_err_t httpd_start(httpd_handle_t *handle, const httpd_config_t *config)
{
    (void)config;

    *handle = (httpd_handle_t)1;
    return server_start_result;
}

esp_err_t httpd_register_uri_handler(httpd_handle_t handle, const httpd_uri_t *uri)
{
    (void)handle;

    if (registered_route_count < 2)
    {
        registered_routes[registered_route_count++] = *uri;
    }

    return ESP_OK;
}

/* Application callback mock */
static void mock_set_switch(bool state)
{
    callback_state = state;
    callback_count++;
}

static void reset_mocks(void)
{
    callback_state = false;
    callback_count = 0;

    memset(received_body, 0, sizeof(received_body));
    receive_result = 0;

    response_error_status = 0;
    response_408_count = 0;
    response_chunk_count = 0;
    response_type_count = 0;

    registered_route_count = 0;
    server_start_result = ESP_OK;
}

void setUp(void)
{
    reset_mocks();
}

void tearDown(void)
{
}

/* Tests */
void test_web_init_stores_callback(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 15};

    strcpy(received_body, "switch_state=ON");
    receive_result = 15;

    esp_err_t result = handle_http_post(&req);

    TEST_ASSERT_EQUAL_INT(ESP_OK, result);
    TEST_ASSERT_EQUAL_INT(1, callback_count);
    TEST_ASSERT_TRUE(callback_state);
}

void test_web_post_turns_switch_on(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 15};

    strcpy(received_body, "switch_state=ON");
    receive_result = 15;

    TEST_ASSERT_EQUAL_INT(ESP_OK, handle_http_post(&req));
    TEST_ASSERT_EQUAL_INT(1, callback_count);
    TEST_ASSERT_TRUE(callback_state);
}

void test_web_post_turns_switch_off(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 16};

    strcpy(received_body, "switch_state=OFF");
    receive_result = 16;

    TEST_ASSERT_EQUAL_INT(ESP_OK, handle_http_post(&req));
    TEST_ASSERT_EQUAL_INT(1, callback_count);
    TEST_ASSERT_FALSE(callback_state);
}

void test_web_rejects_empty_body(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 0};

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, handle_http_post(&req));
    TEST_ASSERT_EQUAL_INT(HTTPD_400_BAD_REQUEST, response_error_status);
    TEST_ASSERT_EQUAL_INT(0, callback_count);
}

void test_web_rejects_oversized_body(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 100};

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, handle_http_post(&req));
    TEST_ASSERT_EQUAL_INT(HTTPD_400_BAD_REQUEST, response_error_status);
    TEST_ASSERT_EQUAL_INT(0, callback_count);
}

void test_web_rejects_malformed_body(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 5};

    strcpy(received_body, "HELLO");
    receive_result = 5;

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, handle_http_post(&req));
    TEST_ASSERT_EQUAL_INT(HTTPD_400_BAD_REQUEST, response_error_status);
    TEST_ASSERT_EQUAL_INT(0, callback_count);
}

void test_web_rejects_invalid_switch_value(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 18};

    strcpy(received_body, "switch_state=BLINK");
    receive_result = 18;

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, handle_http_post(&req));
    TEST_ASSERT_EQUAL_INT(HTTPD_400_BAD_REQUEST, response_error_status);
    TEST_ASSERT_EQUAL_INT(0, callback_count);
}

void test_web_handles_receive_timeout(void)
{
    appweb_init(mock_set_switch);

    httpd_req_t req = {.content_len = 15};

    receive_result = HTTPD_SOCK_ERR_TIMEOUT;

    TEST_ASSERT_EQUAL_INT(ESP_FAIL, handle_http_post(&req));
    TEST_ASSERT_EQUAL_INT(1, response_408_count);
    TEST_ASSERT_EQUAL_INT(0, callback_count);
}

void test_web_get_returns_default_page(void)
{
    httpd_req_t req = {.content_len = 0};

    TEST_ASSERT_EQUAL_INT(ESP_OK, handle_http_get(&req));
    TEST_ASSERT_EQUAL_INT(1, response_type_count);
    TEST_ASSERT_EQUAL_INT(4, response_chunk_count);
}

void test_web_registers_get_and_post_routes(void)
{
    appweb_start_server();

    TEST_ASSERT_EQUAL_INT(2, registered_route_count);
    TEST_ASSERT_EQUAL_STRING("/", registered_routes[0].uri);
    TEST_ASSERT_EQUAL_STRING("/", registered_routes[1].uri);
    TEST_ASSERT_EQUAL_INT(HTTP_GET, registered_routes[0].method);
    TEST_ASSERT_EQUAL_INT(HTTP_POST, registered_routes[1].method);
}

void test_web_does_not_register_routes_when_server_fails(void)
{
    server_start_result = ESP_FAIL;

    appweb_start_server();

    TEST_ASSERT_EQUAL_INT(0, registered_route_count);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(test_web_init_stores_callback);
    RUN_TEST(test_web_post_turns_switch_on);
    RUN_TEST(test_web_post_turns_switch_off);
    RUN_TEST(test_web_rejects_empty_body);
    RUN_TEST(test_web_rejects_oversized_body);
    RUN_TEST(test_web_rejects_malformed_body);
    RUN_TEST(test_web_rejects_invalid_switch_value);
    RUN_TEST(test_web_handles_receive_timeout);
    RUN_TEST(test_web_get_returns_default_page);
    RUN_TEST(test_web_registers_get_and_post_routes);
    RUN_TEST(test_web_does_not_register_routes_when_server_fails);

    return UNITY_END();
}
