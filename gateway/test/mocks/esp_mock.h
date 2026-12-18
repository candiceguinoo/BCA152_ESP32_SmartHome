
#ifndef ESP_MOCK_H
#define ESP_MOCK_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef int esp_err_t;
typedef const char *esp_event_base_t;
typedef void *esp_netif_t;

#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_NVS_NO_FREE_PAGES 1
#define ESP_ERR_NVS_NEW_VERSION_FOUND 2

#define WIFI_EVENT_LABEL "WIFI_EVENT"
#define IP_EVENT_LABEL "IP_EVENT"

#define WIFI_EVENT WIFI_EVENT_LABEL
#define IP_EVENT IP_EVENT_LABEL

#define ESP_EVENT_ANY_ID -1
#define WIFI_EVENT_STA_START 1
#define WIFI_EVENT_STA_DISCONNECTED 2
#define IP_EVENT_STA_GOT_IP 3

#define WIFI_AUTH_WPA2_PSK 4
#define WIFI_AUTH_OPEN 0

#define WIFI_PS_MIN_MODEM 1
#define WIFI_MODE_STA 1
#define WIFI_IF_STA 0

#define IPSTR "%d.%d.%d.%d"
#define IP2STR(ip) (ip)->addr[0], (ip)->addr[1], (ip)->addr[2], (ip)->addr[3]

#define ESP_ERROR_CHECK(x) ((void)(x))
#define WIFI_INIT_CONFIG_DEFAULT() {0}

typedef struct {
    int authmode;
} wifi_threshold_t;

typedef struct {
    bool capable;
    bool required;
} wifi_pmf_t;

typedef struct {
    uint8_t ssid[32];
    uint8_t password[64];
    wifi_threshold_t threshold;
    wifi_pmf_t pmf_cfg;
} wifi_sta_config_t;

typedef struct {
    wifi_sta_config_t sta;
} wifi_config_t;

typedef struct {
    int dummy;
} wifi_init_config_t;

typedef struct {
    int reason;
} wifi_event_sta_disconnected_t;

typedef struct {
    struct {
        struct {
            uint8_t addr[4];
        } ip;
    } ip_info;
} ip_event_got_ip_t;

typedef void (*esp_event_handler_t)(
    void *, esp_event_base_t, int32_t, void *
);

esp_err_t nvs_flash_init(void);
esp_err_t nvs_flash_erase(void);

esp_err_t esp_netif_init(void);
esp_netif_t *esp_netif_create_default_wifi_sta(void);

esp_err_t esp_event_loop_create_default(void);
esp_err_t esp_event_handler_register(
    esp_event_base_t, int32_t, esp_event_handler_t, void *
);

esp_err_t esp_wifi_connect(void);
esp_err_t esp_wifi_init(const wifi_init_config_t *);
esp_err_t esp_wifi_set_ps(int);
esp_err_t esp_wifi_set_mode(int);
esp_err_t esp_wifi_set_config(int, const wifi_config_t *);
esp_err_t esp_wifi_start(void);

const char *esp_err_to_name(esp_err_t);

#define ESP_LOGI(tag, format, ...) ((void)0)
#define ESP_LOGW(tag, format, ...) ((void)0)
#define ESP_LOGE(tag, format, ...) ((void)0)

#endif
