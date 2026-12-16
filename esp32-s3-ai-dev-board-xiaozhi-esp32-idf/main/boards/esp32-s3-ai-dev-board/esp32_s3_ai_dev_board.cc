#include "wifi_board.h"
#include "codecs/no_audio_codec.h"
#include "display/display.h"
#include "usb_uvc_camera.h"
#include "config.h"

#include <driver/gpio.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#define TAG "Esp32S3AiDevBoard"

class Esp32S3AiDevBoard : public WifiBoard {
private:
    UsbUvcCamera* camera_ = nullptr;

    void InitializeSpeakerAmp() {
        // NS4168 CTRL levels: 0~0.4V shutdown, 0.9~1.15V left, 1.5V~VDD right.
        // Board has 10k pull-up to 3.3V => right channel. Drive high to keep that mode.
        gpio_config_t io_conf = {
            .pin_bit_mask = (1ULL << AUDIO_I2S_SPK_GPIO_CTRL),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&io_conf));
        gpio_set_level(AUDIO_I2S_SPK_GPIO_CTRL, 1);
    }

    void InitializeCameraPower() {
        gpio_config_t io_conf = {
            .pin_bit_mask = (1ULL << USB_CAMERA_PWR_GPIO),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        ESP_ERROR_CHECK(gpio_config(&io_conf));
        gpio_set_level(USB_CAMERA_PWR_GPIO, 1);
        ESP_LOGI(TAG, "Camera PWR GPIO%d HIGH (MOS on)", USB_CAMERA_PWR_GPIO);
        vTaskDelay(pdMS_TO_TICKS(300));
    }

    void InitializeCamera() {
        ESP_LOGI(TAG, "Init USB UVC camera (DM=GPIO%d DP=GPIO%d PWR=GPIO%d)", USB_CAMERA_DM_GPIO,
                 USB_CAMERA_DP_GPIO, USB_CAMERA_PWR_GPIO);
        camera_ = new UsbUvcCamera();
    }

public:
    Esp32S3AiDevBoard() {
        InitializeCameraPower();
        InitializeSpeakerAmp();
        InitializeCamera();
    }

    virtual Display* GetDisplay() override {
        static NoDisplay display;
        return &display;
    }

    virtual AudioCodec* GetAudioCodec() override {
        // CTRL@3.3V selects NS4168 right channel; put playback data in that slot.
        static NoAudioCodecSimplex audio_codec(
            AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK, AUDIO_I2S_SPK_GPIO_DOUT,
            I2S_STD_SLOT_RIGHT,
            AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS, AUDIO_I2S_MIC_GPIO_DIN,
            I2S_STD_SLOT_LEFT);
        return &audio_codec;
    }

    virtual Camera* GetCamera() override {
        return camera_;
    }
};

DECLARE_BOARD(Esp32S3AiDevBoard);
