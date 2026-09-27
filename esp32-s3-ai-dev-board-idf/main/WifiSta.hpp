#pragma once

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "nvs_flash.h"
#include <cstring>

class WifiSta
{
public:
    // Hard-coded Wi-Fi credentials
    static constexpr const char *kSsid = "wheat-banana";
    static constexpr const char *kPassword = "p1224657851";

    WifiSta()
    {
        esp_err_t ret = nvs_flash_init();
        if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
        {
            ESP_ERROR_CHECK(nvs_flash_erase());
            ret = nvs_flash_init();
        }
        ESP_ERROR_CHECK(ret);

        ESP_ERROR_CHECK(esp_netif_init());
        ESP_ERROR_CHECK(esp_event_loop_create_default());
    }

    bool start()
    {
        if (started_)
        {
            return true;
        }

        esp_netif_create_default_wifi_sta();

        wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
        ESP_ERROR_CHECK(esp_wifi_init(&cfg));

        ESP_ERROR_CHECK(esp_event_handler_instance_register(
            WIFI_EVENT, ESP_EVENT_ANY_ID, &WifiSta::eventHandler, this, nullptr));
        ESP_ERROR_CHECK(esp_event_handler_instance_register(
            IP_EVENT, IP_EVENT_STA_GOT_IP, &WifiSta::eventHandler, this, nullptr));

        wifi_config_t wifi_config = {};
        std::strncpy(reinterpret_cast<char *>(wifi_config.sta.ssid), kSsid, sizeof(wifi_config.sta.ssid) - 1);
        std::strncpy(reinterpret_cast<char *>(wifi_config.sta.password), kPassword, sizeof(wifi_config.sta.password) - 1);
        wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;

        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
        ESP_ERROR_CHECK(esp_wifi_start());

        started_ = true;
        ESP_LOGI(TAG, "Connecting to SSID %s", kSsid);
        return true;
    }

    bool isConnected() const { return connected_; }

    const char *ipAddress() const { return ip_; }

private:
    static constexpr const char *TAG = "WifiSta";

    bool started_ = false;
    bool connected_ = false;
    char ip_[16] = {};

    static void eventHandler(void *arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
    {
        auto *self = static_cast<WifiSta *>(arg);
        if (self)
        {
            self->handleEvent(event_base, event_id, event_data);
        }
    }

    void handleEvent(esp_event_base_t event_base, int32_t event_id, void *event_data)
    {
        if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
        {
            esp_wifi_connect();
        }
        else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
        {
            connected_ = false;
            ip_[0] = '\0';
            ESP_LOGW(TAG, "Disconnected, reconnecting");
            esp_wifi_connect();
        }
        else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
        {
            auto *event = static_cast<ip_event_got_ip_t *>(event_data);
            snprintf(ip_, sizeof(ip_), IPSTR, IP2STR(&event->ip_info.ip));
            connected_ = true;
            ESP_LOGI(TAG, "Got IP: %s — open http://%s/", ip_, ip_);
        }
    }
};
