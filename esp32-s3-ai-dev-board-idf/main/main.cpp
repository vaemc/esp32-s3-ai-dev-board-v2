#include "HttpServer.hpp"
#include "MotorDriver.hpp"
#include "WifiSta.hpp"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static constexpr const char *TAG = "Main";

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 motor web controller starting");

    MotorDriver::instance().init();

    static WifiSta wifi;
    wifi.start();

    static HttpServer http;
    ESP_ERROR_CHECK(http.start(&wifi));

    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
