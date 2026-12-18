
#ifndef MOCK_ESP_HTTP_SERVER_H
#define MOCK_ESP_HTTP_SERVER_H

#include <stddef.h>
#include "esp_err.h"

#define HTTPD_RESP_USE_STRLEN (-1)
#define HTTPD_400_BAD_REQUEST 400
#define HTTPD_SOCK_ERR_TIMEOUT -2

typedef void *httpd_handle_t;

typedef enum {
    HTTP_GET,
    HTTP_POST
} httpd_method_t;

typedef struct {
    size_t content_len;
} httpd_req_t;

typedef esp_err_t (*httpd_uri_func)(httpd_req_t *req);

typedef struct {
    const char *uri;
    httpd_method_t method;
    httpd_uri_func handler;
    void *user_ctx;
} httpd_uri_t;

typedef struct {
    int dummy;
} httpd_config_t;

#define HTTPD_DEFAULT_CONFIG() ((httpd_config_t){0})

esp_err_t httpd_resp_set_type(httpd_req_t *req, const char *type);
esp_err_t httpd_resp_send_chunk(httpd_req_t *req, const char *buf, ssize_t buf_len);
esp_err_t httpd_resp_send_err(httpd_req_t *req, int status, const char *message);
esp_err_t httpd_resp_send_408(httpd_req_t *req);
int httpd_req_recv(httpd_req_t *req, char *buf, size_t buf_len);
esp_err_t httpd_start(httpd_handle_t *handle, const httpd_config_t *config);
esp_err_t httpd_register_uri_handler(httpd_handle_t handle, const httpd_uri_t *uri);

#endif
