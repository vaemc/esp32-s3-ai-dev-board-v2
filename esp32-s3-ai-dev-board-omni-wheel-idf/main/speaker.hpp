#pragma once

#include "board_config.hpp"
#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <vector>

// Minimal I2S TX path for NS4168 (pins match xiaozhi esp32-s3-ai-dev-board).
// Input: little-endian mono int16 PCM @ board::kAudioSampleRate
class Speaker
{
public:
    static Speaker &instance()
    {
        static Speaker inst;
        return inst;
    }

    esp_err_t init()
    {
        if (ready_)
        {
            return ESP_OK;
        }

        gpio_config_t io = {};
        io.pin_bit_mask = 1ULL << board::kSpkCtrl;
        io.mode = GPIO_MODE_OUTPUT;
        io.pull_up_en = GPIO_PULLUP_DISABLE;
        io.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io.intr_type = GPIO_INTR_DISABLE;
        ESP_ERROR_CHECK(gpio_config(&io));
        gpio_set_level(board::kSpkCtrl, 1); // NS4168 right channel

        i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
        chan_cfg.dma_desc_num = 8;
        chan_cfg.dma_frame_num = 256;
        chan_cfg.auto_clear_after_cb = true;
        ESP_ERROR_CHECK(i2s_new_channel(&chan_cfg, &tx_, nullptr));

        i2s_std_config_t std_cfg = {};
        std_cfg.clk_cfg.sample_rate_hz = board::kAudioSampleRate;
        std_cfg.clk_cfg.clk_src = I2S_CLK_SRC_DEFAULT;
        std_cfg.clk_cfg.mclk_multiple = I2S_MCLK_MULTIPLE_256;
        std_cfg.slot_cfg.data_bit_width = I2S_DATA_BIT_WIDTH_32BIT;
        std_cfg.slot_cfg.slot_bit_width = I2S_SLOT_BIT_WIDTH_AUTO;
        std_cfg.slot_cfg.slot_mode = I2S_SLOT_MODE_MONO;
        std_cfg.slot_cfg.slot_mask = I2S_STD_SLOT_RIGHT; // CTRL@3.3V => right
        std_cfg.slot_cfg.ws_width = I2S_DATA_BIT_WIDTH_32BIT;
        std_cfg.slot_cfg.ws_pol = false;
        std_cfg.slot_cfg.bit_shift = true;
        std_cfg.slot_cfg.left_align = true;
        std_cfg.slot_cfg.big_endian = false;
        std_cfg.slot_cfg.bit_order_lsb = false;
        std_cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
        std_cfg.gpio_cfg.bclk = board::kSpkBclk;
        std_cfg.gpio_cfg.ws = board::kSpkLrck;
        std_cfg.gpio_cfg.dout = board::kSpkDout;
        std_cfg.gpio_cfg.din = I2S_GPIO_UNUSED;
        std_cfg.gpio_cfg.invert_flags.mclk_inv = false;
        std_cfg.gpio_cfg.invert_flags.bclk_inv = false;
        std_cfg.gpio_cfg.invert_flags.ws_inv = false;

        ESP_ERROR_CHECK(i2s_channel_init_std_mode(tx_, &std_cfg));

        mutex_ = xSemaphoreCreateMutex();
        configASSERT(mutex_ != nullptr);
        ready_ = true;
        ESP_LOGI(TAG, "Speaker I2S ready @ %d Hz", board::kAudioSampleRate);
        return ESP_OK;
    }

    bool isSpeaking() const { return speaking_.load(); }

    // Begin a shout session. Returns false if another session is active.
    bool beginSession()
    {
        if (!ready_)
        {
            return false;
        }
        bool expected = false;
        if (!speaking_.compare_exchange_strong(expected, true))
        {
            return false;
        }
        stop_requested_ = false;
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(200)) != pdTRUE)
        {
            speaking_ = false;
            return false;
        }
        esp_err_t err = i2s_channel_enable(tx_);
        xSemaphoreGive(mutex_);
        if (err != ESP_OK)
        {
            speaking_ = false;
            ESP_LOGE(TAG, "i2s enable failed: %s", esp_err_to_name(err));
            return false;
        }
        ESP_LOGI(TAG, "Shout session started");
        return true;
    }

    void requestStop() { stop_requested_ = true; }

    bool stopRequested() const { return stop_requested_.load(); }

    // Write PCM int16 LE mono samples. Returns false if session should end.
    bool writePcm16(const int16_t *samples, size_t count)
    {
        if (!speaking_ || stop_requested_ || samples == nullptr || count == 0)
        {
            return false;
        }

        scratch_.resize(count);
        constexpr int32_t kVolumeQ16 = 65536; // 100%
        for (size_t i = 0; i < count; ++i)
        {
            scratch_[i] = static_cast<int32_t>(samples[i]) * kVolumeQ16;
        }

        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(200)) != pdTRUE)
        {
            return false;
        }
        size_t written = 0;
        esp_err_t err = i2s_channel_write(tx_, scratch_.data(), count * sizeof(int32_t), &written, pdMS_TO_TICKS(500));
        xSemaphoreGive(mutex_);
        return err == ESP_OK && !stop_requested_;
    }

    void endSession()
    {
        stop_requested_ = true;
        const bool was_speaking = speaking_.exchange(false);
        if (!was_speaking)
        {
            stop_requested_ = false;
            return;
        }
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(500)) == pdTRUE)
        {
            i2s_channel_disable(tx_);
            xSemaphoreGive(mutex_);
        }
        stop_requested_ = false;
        ESP_LOGI(TAG, "Shout session ended");
    }

private:
    Speaker() = default;

    static constexpr const char *TAG = "Speaker";

    i2s_chan_handle_t tx_ = nullptr;
    SemaphoreHandle_t mutex_ = nullptr;
    std::vector<int32_t> scratch_;
    std::atomic<bool> speaking_{false};
    std::atomic<bool> stop_requested_{false};
    bool ready_ = false;
};
