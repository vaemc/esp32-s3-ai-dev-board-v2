#include "led_driver.hpp"

#include "led_strip_encoder.h"

#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include <cmath>
#include <cstring>

namespace {

constexpr const char *TAG = "LedDriver";

constexpr uint32_t kResolutionHz = 10000000; // 10MHz → 1 tick = 0.1us
constexpr uint32_t kTickMs = 10;             // 动画任务轮询周期（100Hz tick 下 = 1 tick，绝不能是 0）
constexpr uint32_t kMinFrameMs = 16;         // 速度 100% → 约 60fps
constexpr uint32_t kMaxFrameMs = 160;        // 速度 0% → 约 6fps
constexpr uint32_t kMinPeriodMs = 600;
constexpr uint32_t kMaxPeriodMs = 8000;
constexpr float kPi = 3.14159265358979323846f;

// pct 0..100 把 a（0%）线性映射到 b（100%），要求 a >= b
constexpr uint32_t lerpDown(uint32_t a, uint32_t b, uint8_t pct)
{
    return a - ((a - b) * static_cast<uint32_t>(pct)) / 100u;
}

uint8_t scaleChan(uint8_t c, uint16_t s)
{
    return static_cast<uint8_t>((static_cast<uint32_t>(c) * s) / 1000u);
}

/** HSV → RGB：hue 0..359，sat/val 0..255 */
void hsv2rgb(uint16_t hue, uint8_t sat, uint8_t val, uint8_t &r, uint8_t &g, uint8_t &b)
{
    if (sat == 0) {
        r = g = b = val;
        return;
    }
    const uint8_t sector = static_cast<uint8_t>(hue / 60u);
    const uint16_t rem = (static_cast<uint16_t>(hue % 60u) * 255u) / 60u;
    const uint8_t p = static_cast<uint8_t>((static_cast<uint16_t>(val) * (255u - sat)) / 255u);
    const uint8_t q = static_cast<uint8_t>(
        (static_cast<uint16_t>(val) * (255u - (static_cast<uint16_t>(sat) * rem) / 255u)) / 255u);
    const uint8_t t = static_cast<uint8_t>(
        (static_cast<uint16_t>(val) * (255u - (static_cast<uint16_t>(sat) * (255u - rem)) / 255u)) /
        255u);
    switch (sector) {
    case 0: r = val; g = t;   b = p;   break;
    case 1: r = q;   g = val; b = p;   break;
    case 2: r = p;   g = val; b = t;   break;
    case 3: r = p;   g = q;   b = val; break;
    case 4: r = t;   g = p;   b = val; break;
    default: r = val; g = p;  b = q;   break;
    }
}

uint32_t nowMs()
{
    return static_cast<uint32_t>(esp_timer_get_time() / 1000);
}

} // namespace

LedDriver &LedDriver::instance()
{
    static LedDriver inst;
    return inst;
}

esp_err_t LedDriver::init()
{
    if (ready_) {
        return ESP_OK;
    }

    mux_ = xSemaphoreCreateMutex();
    if (!mux_) {
        return ESP_ERR_NO_MEM;
    }

    rmt_tx_channel_config_t tx_cfg = {};
    tx_cfg.clk_src = RMT_CLK_SRC_DEFAULT;
    tx_cfg.gpio_num = board::kLedWs2812Pin;
    tx_cfg.mem_block_symbols = 256;
    tx_cfg.resolution_hz = kResolutionHz;
    tx_cfg.trans_queue_depth = 4;
    esp_err_t err = rmt_new_tx_channel(&tx_cfg, &chan_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_new_tx_channel: %s", esp_err_to_name(err));
        return err;
    }

    led_strip_encoder_config_t enc_cfg = {};
    enc_cfg.resolution = kResolutionHz;
    err = rmt_new_led_strip_encoder(&enc_cfg, &encoder_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_new_led_strip_encoder: %s", esp_err_to_name(err));
        return err;
    }

    err = rmt_enable(chan_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "rmt_enable: %s", esp_err_to_name(err));
        return err;
    }

    // 上电默认：灯珠1 蓝色、灯珠2 绿色
    state_[0] = PixelState{Mode::Static, 0, 0, 255, 30, 50};
    if (kCount > 1) {
        state_[1] = PixelState{Mode::Static, 0, 255, 0, 30, 50};
    }
    for (auto &rt : runtime_) {
        rt = Runtime{};
        rt.last_frame_ms = 0;
    }

    ready_ = true;
    xTaskCreate(&LedDriver::taskEntry, "led_anim", 4096, this, 3, nullptr);
    ESP_LOGI(TAG, "WS2812B ready: GPIO%d × %u", static_cast<int>(board::kLedWs2812Pin),
             static_cast<unsigned>(kCount));
    return ESP_OK;
}

void LedDriver::taskEntry(void *arg)
{
    auto *self = static_cast<LedDriver *>(arg);
    while (true) {
        self->tick();
        // 保证至少 1 个 tick，避免 pdMS_TO_TICKS 向下取整为 0 导致忙循环饿死 IDLE
        TickType_t ticks = pdMS_TO_TICKS(kTickMs);
        vTaskDelay(ticks > 0 ? ticks : 1);
    }
}

void LedDriver::tick()
{
    if (!ready_) {
        return;
    }

    const uint32_t now = nowMs();
    bool dirty = false;

    xSemaphoreTake(static_cast<SemaphoreHandle_t>(mux_), portMAX_DELAY);
    for (size_t i = 0; i < kCount; ++i) {
        PixelState &st = state_[i];
        Runtime &rt = runtime_[i];

        const uint32_t interval = lerpDown(kMaxFrameMs, kMinFrameMs, st.speed);
        if (now - rt.last_frame_ms < interval) {
            continue;
        }
        rt.last_frame_ms = now;

        uint8_t r = 0, g = 0, b = 0;
        if (st.mode != Mode::Off) {
            rt.phase_ms += interval;
            const uint32_t period = lerpDown(kMaxPeriodMs, kMinPeriodMs, st.speed);
            const uint16_t ph =
                static_cast<uint16_t>(((static_cast<uint64_t>(rt.phase_ms) * 1000u) / period) % 1000u);

            switch (st.mode) {
            case Mode::Static:
                r = st.r;
                g = st.g;
                b = st.b;
                break;
            case Mode::Breathing: {
                const int16_t wave =
                    static_cast<int16_t>(sinf(static_cast<float>(ph) / 1000.0f * 2.0f * kPi) * 500.0f +
                                         500.0f);
                const uint16_t s = static_cast<uint16_t>(wave);
                r = scaleChan(st.r, s);
                g = scaleChan(st.g, s);
                b = scaleChan(st.b, s);
                break;
            }
            case Mode::Rainbow:
                hsv2rgb(static_cast<uint16_t>((static_cast<uint32_t>(ph) * 360u) / 1000u), 255, 255, r,
                        g, b);
                break;
            case Mode::Blink:
                if (ph < 500) {
                    r = st.r;
                    g = st.g;
                    b = st.b;
                }
                break;
            case Mode::Fade: {
                const uint16_t s =
                    (ph < 500) ? static_cast<uint16_t>(ph * 2) : static_cast<uint16_t>((1000u - ph) * 2);
                r = scaleChan(st.r, s);
                g = scaleChan(st.g, s);
                b = scaleChan(st.b, s);
                break;
            }
            case Mode::Random: {
                const bool first_half = ph < 500;
                if (first_half && !rt.rand_first_half) {
                    rt.rand_r = static_cast<uint8_t>(esp_random() & 0xFF);
                    rt.rand_g = static_cast<uint8_t>(esp_random() & 0xFF);
                    rt.rand_b = static_cast<uint8_t>(esp_random() & 0xFF);
                }
                rt.rand_first_half = first_half;
                r = rt.rand_r;
                g = rt.rand_g;
                b = rt.rand_b;
                break;
            }
            default:
                break;
            }
        }

        const uint16_t alpha = (static_cast<uint16_t>(st.brightness) * 255u) / 100u;
        const uint8_t orr = static_cast<uint8_t>((static_cast<uint16_t>(r) * alpha) / 255u);
        const uint8_t ogg = static_cast<uint8_t>((static_cast<uint16_t>(g) * alpha) / 255u);
        const uint8_t obb = static_cast<uint8_t>((static_cast<uint16_t>(b) * alpha) / 255u);

        const uint32_t word = (static_cast<uint32_t>(orr) << 16) |
                              (static_cast<uint32_t>(ogg) << 8) | obb;
        if (word != rt.last_out) {
            rt.last_out = word;
            dirty = true;
        }
        tx_buf_[i * 3 + 0] = ogg; // WS2812 字节顺序 GRB
        tx_buf_[i * 3 + 1] = orr;
        tx_buf_[i * 3 + 2] = obb;
    }

    xSemaphoreGive(static_cast<SemaphoreHandle_t>(mux_));

    // RMT 传输放在锁外：避免持锁阻塞，也避免 RMT 卡死时锁无法释放
    if (!dirty) {
        return;
    }

    // 先回收上一次未完成的事务，防止 flush 超时后 num_trans_inflight 泄漏 → 队列耗尽死锁
    rmt_tx_wait_all_done(chan_, 20);

    rmt_transmit_config_t tx_cfg = {};
    tx_cfg.loop_count = 0;
    esp_err_t err = rmt_transmit(chan_, encoder_, tx_buf_, sizeof(tx_buf_), &tx_cfg);
    if (err == ESP_OK) {
        // 注意：timeout 单位是毫秒（2 颗灯约 110us，50ms 绰绰有余）
        rmt_tx_wait_all_done(chan_, 50);
    } else {
        ESP_LOGW(TAG, "rmt_transmit failed: %s", esp_err_to_name(err));
    }
}

esp_err_t LedDriver::setMask(uint32_t mask, Mode mode, uint8_t r, uint8_t g, uint8_t b,
                             uint8_t brightness, uint8_t speed)
{
    if (!ready_) {
        return ESP_ERR_INVALID_STATE;
    }
    if (brightness > 100) {
        brightness = 100;
    }
    if (speed > 100) {
        speed = 100;
    }
    if ((mask & ((1u << kCount) - 1u)) == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    xSemaphoreTake(static_cast<SemaphoreHandle_t>(mux_), portMAX_DELAY);
    for (size_t i = 0; i < kCount; ++i) {
        if ((mask & (1u << i)) == 0) {
            continue;
        }
        PixelState &st = state_[i];
        if (mode != st.mode) {
            runtime_[i].phase_ms = 0;
        }
        st.mode = mode;
        st.r = r;
        st.g = g;
        st.b = b;
        st.brightness = brightness;
        st.speed = speed;
        runtime_[i].last_frame_ms = 0; // 立即刷新，不等帧间隔
    }
    xSemaphoreGive(static_cast<SemaphoreHandle_t>(mux_));
    return ESP_OK;
}

esp_err_t LedDriver::setPixel(size_t index, Mode mode, uint8_t r, uint8_t g, uint8_t b,
                              uint8_t brightness, uint8_t speed)
{
    if (index >= kCount) {
        return ESP_ERR_INVALID_ARG;
    }
    return setMask(1u << index, mode, r, g, b, brightness, speed);
}

LedDriver::PixelState LedDriver::pixel(size_t index) const
{
    PixelState out{};
    if (index >= kCount || !ready_ || mux_ == nullptr) {
        return out;
    }
    auto self = const_cast<LedDriver *>(this);
    xSemaphoreTake(static_cast<SemaphoreHandle_t>(self->mux_), portMAX_DELAY);
    out = self->state_[index];
    xSemaphoreGive(static_cast<SemaphoreHandle_t>(self->mux_));
    return out;
}
