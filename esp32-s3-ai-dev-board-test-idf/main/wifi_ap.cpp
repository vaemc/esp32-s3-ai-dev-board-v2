#include "wifi_ap.hpp"
#include "board_pins.hpp"

#include "esp_event.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include <cstring>

namespace {
constexpr const char *TAG = "WifiAp";

void wifiEventHandler(void * /*arg*/, esp_event_base_t event_base, int32_t event_id,
                      void *event_data)
{
    if (event_base != WIFI_EVENT) {
        return;
    }
    if (event_id == WIFI_EVENT_AP_STACONNECTED) {
        auto *evt = static_cast<wifi_event_ap_staconnected_t *>(event_data);
        ESP_LOGI(TAG, "STA joined " MACSTR, MAC2STR(evt->mac));
    } else if (event_id == WIFI_EVENT_AP_START) {
        ESP_LOGI(TAG, "AP up SSID=\"%s\" (open) → http://192.168.4.1/", board::kApSsid);
    }
}
} // namespace

WifiAp &WifiAp::instance()
{
    static WifiAp inst;
    return inst;
}

esp_err_t WifiAp::start()
{
    if (started_) {
        return ESP_OK;
    }

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    assert(esp_netif_create_default_wifi_ap());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                        &wifiEventHandler, nullptr, nullptr));

    wifi_config_t ap = {};
    std::strncpy(reinterpret_cast<char *>(ap.ap.ssid), board::kApSsid, sizeof(ap.ap.ssid));
    ap.ap.ssid_len = static_cast<uint8_t>(std::strlen(board::kApSsid));
    ap.ap.password[0] = '\0';
    ap.ap.channel = board::kApChannel;
    ap.ap.max_connection = board::kApMaxConn;
    ap.ap.authmode = WIFI_AUTH_OPEN;
    ap.ap.pmf_cfg.required = false;

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap));
    ESP_ERROR_CHECK(esp_wifi_start());

    started_ = true;
    return ESP_OK;
}
