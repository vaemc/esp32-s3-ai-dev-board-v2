#pragma once

#include "board_pins.hpp"
#include "driver/rmt_encoder.h"
#include "driver/rmt_tx.h"
#include "esp_err.h"

#include <array>
#include <cstdint>

// WS2812B 双灯珠驱动（GPIO39，RMT 输出）
// - 每颗灯珠独立保存颜色 / 模式 / 亮度 / 速度
// - 动画在独立任务里非阻塞计算，颜色没变不重复刷灯
class LedDriver {
public:
    static constexpr size_t kCount = board::kLedCount;

    enum class Mode : uint8_t { Off = 0, Static, Breathing, Rainbow, Blink, Fade, Random };

    struct PixelState {
        Mode mode = Mode::Static;
        uint8_t r = 255;
        uint8_t g = 0;
        uint8_t b = 85;
        uint8_t brightness = 30; // 0..100 %
        uint8_t speed = 50;      // 0..100 %，越大动画越快
    };

    static LedDriver &instance();

    esp_err_t init();

    /** 批量设置：mask 的 bit i 对应第 i 颗灯珠（bit0 = 灯珠 1） */
    esp_err_t setMask(uint32_t mask, Mode mode, uint8_t r, uint8_t g, uint8_t b,
                      uint8_t brightness, uint8_t speed);
    /** 单颗设置 */
    esp_err_t setPixel(size_t index, Mode mode, uint8_t r, uint8_t g, uint8_t b,
                       uint8_t brightness, uint8_t speed);

    PixelState pixel(size_t index) const;

private:
    LedDriver() = default;

    struct Runtime {
        uint32_t last_frame_ms = 0;
        uint32_t phase_ms = 0;
        uint32_t last_out = 0xFFFFFFFFu; // 上一次输出的打包颜色，用于去重
        uint8_t rand_r = 0, rand_g = 0, rand_b = 0;
        bool rand_first_half = false;
    };

    static void taskEntry(void *arg);
    void tick();

    bool ready_ = false;
    rmt_channel_handle_t chan_ = nullptr;
    rmt_encoder_handle_t encoder_ = nullptr;
    void *mux_ = nullptr; // SemaphoreHandle_t

    std::array<PixelState, kCount> state_{};
    std::array<Runtime, kCount> runtime_{};
    uint8_t tx_buf_[kCount * 3]{}; // GRB per pixel
};
