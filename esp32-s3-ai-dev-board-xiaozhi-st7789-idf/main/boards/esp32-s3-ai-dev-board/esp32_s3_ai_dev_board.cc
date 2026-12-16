#include "codecs/no_audio_codec.h"
#include "config.h"
#include "display/lcd_display.h"
#include "motion_controller.h"
#include "usb_uvc_camera.h"
#include "wifi_board.h"

#include <driver/gpio.h>
#include <driver/spi_master.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_log.h>

#define TAG "Esp32S3AiDevBoard"

class Esp32S3AiDevBoard : public WifiBoard {
private:
    UsbUvcCamera* camera_ = nullptr;
    Display* display_ = nullptr;
    MotionController* motion_ = nullptr;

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

    void InitializeSpi() {
        ESP_LOGI(TAG, "Initialize SPI bus for ST7789 (SCLK=%d MOSI=%d)", DISPLAY_SPI_SCLK_PIN,
                 DISPLAY_SPI_MOSI_PIN);
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = DISPLAY_SPI_MOSI_PIN;
        buscfg.miso_io_num = GPIO_NUM_NC;
        buscfg.sclk_io_num = DISPLAY_SPI_SCLK_PIN;
        buscfg.quadwp_io_num = GPIO_NUM_NC;
        buscfg.quadhd_io_num = GPIO_NUM_NC;
        buscfg.data4_io_num = GPIO_NUM_NC;
        buscfg.data5_io_num = GPIO_NUM_NC;
        buscfg.data6_io_num = GPIO_NUM_NC;
        buscfg.data7_io_num = GPIO_NUM_NC;
        buscfg.max_transfer_sz = DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(uint16_t);
        ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &buscfg, SPI_DMA_CH_AUTO));
    }

    void InitializeSt7789Display() {
        ESP_LOGI(TAG, "Init ST7789 %dx%d (CS=%d DC=%d RST=%d BLK=%d)", DISPLAY_WIDTH,
                 DISPLAY_HEIGHT, DISPLAY_SPI_CS_PIN, DISPLAY_SPI_DC_PIN, DISPLAY_SPI_RESET_PIN,
                 DISPLAY_BACKLIGHT_PIN);

        esp_lcd_panel_io_handle_t io_handle = nullptr;
        esp_lcd_panel_io_spi_config_t io_config = {};
        io_config.cs_gpio_num = DISPLAY_SPI_CS_PIN;
        io_config.dc_gpio_num = DISPLAY_SPI_DC_PIN;
        io_config.spi_mode = DISPLAY_SPI_MODE;
        io_config.pclk_hz = DISPLAY_SPI_SCLK_HZ;
        io_config.trans_queue_depth = 10;
        io_config.lcd_cmd_bits = 8;
        io_config.lcd_param_bits = 8;
        // Give CS a little setup/hold margin on long jumper wires.
        io_config.cs_ena_pretrans = 2;
        io_config.cs_ena_posttrans = 2;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI3_HOST, &io_config, &io_handle));

        esp_lcd_panel_handle_t panel_handle = nullptr;
        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.reset_gpio_num = DISPLAY_SPI_RESET_PIN;
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        panel_config.bits_per_pixel = 16;

        ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(io_handle, &panel_config, &panel_handle));
        ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_handle));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel_handle));
        ESP_ERROR_CHECK(esp_lcd_panel_invert_color(panel_handle, DISPLAY_INVERT_COLOR));
        // Leave mirror to SpiLcdDisplay / LVGL port (avoid applying it twice).
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel_handle, true));

        display_ = new SpiLcdDisplay(io_handle, panel_handle, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                     DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y, DISPLAY_MIRROR_X,
                                     DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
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
        InitializeSpi();
        InitializeSt7789Display();
        InitializeCamera();
        motion_ = new MotionController();
        GetBacklight()->RestoreBrightness();
    }

    virtual Display* GetDisplay() override { return display_; }

    virtual Backlight* GetBacklight() override {
        // Higher PWM freq reduces visible banding that looks like horizontal flicker.
        static PwmBacklight backlight(DISPLAY_BACKLIGHT_PIN, DISPLAY_BACKLIGHT_OUTPUT_INVERT,
                                      50000);
        return &backlight;
    }

    virtual AudioCodec* GetAudioCodec() override {
        // CTRL@3.3V selects NS4168 right channel; put playback data in that slot.
        static NoAudioCodecSimplex audio_codec(AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
                                               AUDIO_I2S_SPK_GPIO_BCLK, AUDIO_I2S_SPK_GPIO_LRCK,
                                               AUDIO_I2S_SPK_GPIO_DOUT, I2S_STD_SLOT_RIGHT,
                                               AUDIO_I2S_MIC_GPIO_SCK, AUDIO_I2S_MIC_GPIO_WS,
                                               AUDIO_I2S_MIC_GPIO_DIN, I2S_STD_SLOT_LEFT);
        return &audio_codec;
    }

    virtual Camera* GetCamera() override { return camera_; }
};

DECLARE_BOARD(Esp32S3AiDevBoard);
