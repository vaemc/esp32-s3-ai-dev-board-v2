#include "drive_controller.hpp"
#include "http_server.hpp"
#include "speaker.hpp"
#include "wifi_sta.hpp"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static constexpr const char *TAG = "Main";

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 omni-wheel controller starting");

    DriveController::instance().init();
    ESP_ERROR_CHECK(Speaker::instance().init());

    static WifiSta wifi;
    wifi.start();

    static HttpServer http;
    ESP_ERROR_CHECK(http.start(&wifi));

    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
