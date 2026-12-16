#include "audio_loopback.hpp"
#include "led_driver.hpp"
#include "motor_driver.hpp"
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
    ESP_LOGI(TAG, "====== ESP32-S3 AI Dev Board · 综合示例 ======");
    ESP_LOGI(TAG, "Motors×4 | Servos×7 | WS2812B×2 | USB UVC | SoftAP Web UI | 音频");

    ESP_ERROR_CHECK(UsbCamera::instance().setPower(false));
    ESP_ERROR_CHECK(MotorDriver::instance().init());
    ESP_ERROR_CHECK(ServoDriver::instance().init());
    ESP_ERROR_CHECK(LedDriver::instance().init());
    ESP_ERROR_CHECK(AudioLoopback::start());
    ESP_ERROR_CHECK(WifiAp::instance().start());
    ESP_ERROR_CHECK(WebServer::instance().start());
    ESP_ERROR_CHECK(UsbCamera::instance().start());

    ESP_LOGI(TAG, "就绪");
    ESP_LOGI(TAG, "  1) 连接 Wi-Fi: %s（无密码）", WifiAp::instance().ssid());
    ESP_LOGI(TAG, "  2) 打开浏览器: http://192.168.4.1/");
    ESP_LOGI(TAG, "  3) 五个 Tab: 电机 / 舵机 / 摄像头 / 灯珠 / 音频");
    ESP_LOGI(TAG, "  4) 按住 BOOT0(IO0) 录音，松开播放；网页可播内嵌 WAV");

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(10000));
    }
}
