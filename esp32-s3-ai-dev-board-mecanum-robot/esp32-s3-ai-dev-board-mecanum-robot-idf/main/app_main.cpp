#include "mecanum_drive.hpp"
#include "servo_driver.hpp"
#include "usb_camera.hpp"
#include "web_server.hpp"
#include "wifi_ap.hpp"

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
constexpr const char *TAG = "app";
} // namespace

extern "C" void app_main(void)
{
    ESP_LOGI(TAG, "====== ESP32-S3 AI Dev Board · Mecanum Robot ======");
    ESP_LOGI(TAG, "10-dir drive | Servo GPIO38 | USB UVC stream | SoftAP Web UI");

    // 上电先拉高 GPIO40，给 USB 摄像头 MOS 管供电，再启动 USB Host 枚举
    ESP_ERROR_CHECK(UsbCamera::instance().setPower(true));
    ESP_ERROR_CHECK(MecanumDrive::instance().init());
    ESP_ERROR_CHECK(ServoDriver::instance().init());
    ESP_ERROR_CHECK(WifiAp::instance().start());
    ESP_ERROR_CHECK(WebServer::instance().start());
    ESP_ERROR_CHECK(UsbCamera::instance().start());

    ESP_LOGI(TAG, "就绪");
    ESP_LOGI(TAG, "  1) 连接 Wi-Fi: %s（无密码）", WifiAp::instance().ssid());
    ESP_LOGI(TAG, "  2) 浏览器打开: http://192.168.4.1/");
    ESP_LOGI(TAG, "  3) 十方向遥控 + 舵机滑块 + 摄像头预览");

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
