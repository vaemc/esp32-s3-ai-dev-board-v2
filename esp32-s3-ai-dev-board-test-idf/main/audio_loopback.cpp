#include "audio_loopback.hpp"
#include "board_pins.hpp"

#include "driver/gpio.h"
#include "driver/i2s_std.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>

extern "C" {
extern const uint8_t test_wav_start[] asm("_binary_test_wav_start");
extern const uint8_t test_wav_end[] asm("_binary_test_wav_end");
}

namespace {

constexpr const char *TAG = "audio_loop";
constexpr int kFrameSamples = 320; // 20 ms @ 16 kHz
constexpr int kMaxSeconds = 8;
constexpr int kMaxSamples = board::kAudioSampleRate * kMaxSeconds;
constexpr int kVolumePct = 80;

enum class AudioState : uint8_t { Idle, Recording, Playing, PlayingWav };

i2s_chan_handle_t s_tx = nullptr;
i2s_chan_handle_t s_rx = nullptr;
int16_t *s_pcm = nullptr;
// 立体声一帧 2.5KB，不能放在 audio_loop 的 4KB 栈上
int32_t s_tx_raw[kFrameSamples * 2];
SemaphoreHandle_t s_lock = nullptr;
std::atomic<AudioState> s_state{AudioState::Idle};
std::atomic<bool> s_wav_pending{false};

struct WavPcm {
    const uint8_t *data = nullptr;
    int samples = 0;
    int rate = 0;
    int channels = 0;
};

uint16_t rd16(const uint8_t *p)
{
    return static_cast<uint16_t>(p[0] | (p[1] << 8));
}

uint32_t rd32(const uint8_t *p)
{
    return static_cast<uint32_t>(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
}

bool parse_wav(const uint8_t *buf, size_t size, WavPcm *out)
{
    if (size < 12 || std::memcmp(buf, "RIFF", 4) != 0 || std::memcmp(buf + 8, "WAVE", 4) != 0) {
        return false;
    }
    size_t off = 12;
    int rate = 0, channels = 0, bits = 0;
    const uint8_t *data = nullptr;
    uint32_t data_bytes = 0;
    while (off + 8 <= size) {
        const uint32_t chunk_id = rd32(buf + off);
        const uint32_t chunk_sz = rd32(buf + off + 4);
        off += 8;
        if (off + chunk_sz > size) {
            break;
        }
        if (chunk_id == 0x20746d66) { // 'fmt '
            if (chunk_sz < 16) {
                return false;
            }
            const uint16_t format = rd16(buf + off);
            channels = rd16(buf + off + 2);
            rate = static_cast<int>(rd32(buf + off + 4));
            bits = rd16(buf + off + 14);
            if (format != 1 || bits != 16 || channels < 1) {
                ESP_LOGE(TAG, "WAV 需 16-bit PCM，format=%u bits=%d ch=%d", format, bits, channels);
                return false;
            }
        } else if (chunk_id == 0x61746164) { // 'data'
            data = buf + off;
            data_bytes = chunk_sz;
        }
        off += (chunk_sz + 1u) & ~1u;
    }
    if (!data || rate <= 0 || channels < 1 || data_bytes < 2) {
        return false;
    }
    out->data = data;
    out->channels = channels;
    out->rate = rate;
    out->samples = static_cast<int>(data_bytes / (static_cast<uint32_t>(channels) * 2u));
    return out->samples > 0;
}

bool boot0_pressed()
{
    return gpio_get_level(board::kBoot0) == 0;
}

void set_spk_amp(bool on)
{
    // 低 = 关断；高 ≈ 3.3V = 右声道。脚上有 10k 上拉，必须输出低，不能悬空。
    gpio_set_level(board::kSpkCtrl, on ? 1 : 0);
}

esp_err_t init_spk_amp()
{
    // 先写输出锁存再使能，避免切成输出时先被上拉拉高。
    set_spk_amp(false);
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << board::kSpkCtrl,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&cfg), TAG, "spk ctrl");
    set_spk_amp(false);
    return ESP_OK;
}

esp_err_t init_boot0()
{
    gpio_config_t cfg = {
        .pin_bit_mask = 1ULL << board::kBoot0,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    return gpio_config(&cfg);
}

static i2s_std_clk_config_t make_clk(uint32_t rate)
{
    i2s_std_clk_config_t clk = {
        .sample_rate_hz = rate,
        .clk_src = I2S_CLK_SRC_DEFAULT,
        .ext_clk_freq_hz = 0,
        .mclk_multiple = I2S_MCLK_MULTIPLE_256,
        .bclk_div = 8,
    };
    return clk;
}

esp_err_t init_i2s()
{
    // ---- Speaker TX：立体声时序，数据放右声道（避免 mono 配置下 NS4168 听起来发快）----
    i2s_chan_config_t tx_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    tx_cfg.dma_desc_num = 6;
    tx_cfg.dma_frame_num = 240;
    tx_cfg.auto_clear_after_cb = true;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&tx_cfg, &s_tx, nullptr), TAG, "tx chan");

    i2s_std_config_t tx_std = {
        .clk_cfg = make_clk(board::kAudioSampleRate),
        .slot_cfg =
            {
                .data_bit_width = I2S_DATA_BIT_WIDTH_32BIT,
                .slot_bit_width = I2S_SLOT_BIT_WIDTH_AUTO,
                .slot_mode = I2S_SLOT_MODE_STEREO,
                .slot_mask = I2S_STD_SLOT_BOTH,
                .ws_width = I2S_DATA_BIT_WIDTH_32BIT,
                .ws_pol = false,
                .bit_shift = true,
                .left_align = true,
                .big_endian = false,
                .bit_order_lsb = false,
            },
        .gpio_cfg =
            {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = board::kSpkBclk,
                .ws = board::kSpkLrck,
                .dout = board::kSpkDout,
                .din = I2S_GPIO_UNUSED,
                .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
            },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_tx, &tx_std), TAG, "tx init");

    // ---- Mic RX：与 xiaozhi NoAudioCodecSimplex 相同（mono + LEFT）----
    i2s_chan_config_t rx_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_1, I2S_ROLE_MASTER);
    rx_cfg.dma_desc_num = 6;
    rx_cfg.dma_frame_num = 240;
    ESP_RETURN_ON_ERROR(i2s_new_channel(&rx_cfg, nullptr, &s_rx), TAG, "rx chan");

    i2s_std_config_t rx_std = {
        .clk_cfg = make_clk(board::kAudioSampleRate),
        .slot_cfg =
            {
                .data_bit_width = I2S_DATA_BIT_WIDTH_32BIT,
                .slot_bit_width = I2S_SLOT_BIT_WIDTH_AUTO,
                .slot_mode = I2S_SLOT_MODE_MONO,
                .slot_mask = I2S_STD_SLOT_LEFT,
                .ws_width = I2S_DATA_BIT_WIDTH_32BIT,
                .ws_pol = false,
                .bit_shift = true,
                .left_align = true,
                .big_endian = false,
                .bit_order_lsb = false,
            },
        .gpio_cfg =
            {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = board::kMicSck,
                .ws = board::kMicWs,
                .dout = I2S_GPIO_UNUSED,
                .din = board::kMicDin,
                .invert_flags = {.mclk_inv = false, .bclk_inv = false, .ws_inv = false},
            },
    };
    ESP_RETURN_ON_ERROR(i2s_channel_init_std_mode(s_rx, &rx_std), TAG, "rx init");
    return ESP_OK;
}

int32_t scale_sample(int16_t s)
{
    const int32_t vol = static_cast<int32_t>((static_cast<double>(kVolumePct) / 100.0) *
                                             (static_cast<double>(kVolumePct) / 100.0) * 65536.0);
    int64_t t = static_cast<int64_t>(s) * vol;
    if (t > INT32_MAX) {
        return INT32_MAX;
    }
    if (t < INT32_MIN) {
        return INT32_MIN;
    }
    return static_cast<int32_t>(t);
}

// 与 NoAudioCodec::Read 相同：32bit → 16bit（>>12）
int read_pcm(int16_t *dst, int samples)
{
    int32_t raw[kFrameSamples];
    if (samples > kFrameSamples) {
        samples = kFrameSamples;
    }
    size_t bytes = 0;
    esp_err_t err =
        i2s_channel_read(s_rx, raw, samples * sizeof(int32_t), &bytes, pdMS_TO_TICKS(200));
    if (err != ESP_OK && err != ESP_ERR_TIMEOUT) {
        return 0;
    }
    samples = static_cast<int>(bytes / sizeof(int32_t));
    for (int i = 0; i < samples; ++i) {
        int32_t v = raw[i] >> 12;
        if (v > INT16_MAX) {
            v = INT16_MAX;
        } else if (v < -INT16_MAX) {
            v = -INT16_MAX;
        }
        dst[i] = static_cast<int16_t>(v);
    }
    return samples;
}

// 立体声写出：L=0，R=PCM（CTRL 选右声道）
void write_pcm(const int16_t *src, int samples)
{
    for (int i = 0; i < samples; ++i) {
        const int32_t v = src ? scale_sample(src[i]) : 0;
        s_tx_raw[2 * i] = 0;
        s_tx_raw[2 * i + 1] = v;
    }
    size_t written = 0;
    i2s_channel_write(s_tx, s_tx_raw, static_cast<size_t>(samples) * 2 * sizeof(int32_t), &written,
                      portMAX_DELAY);
}

int record_while_pressed()
{
    ESP_ERROR_CHECK(i2s_channel_enable(s_rx));
    // 丢掉刚 enable 后的残留 DMA，避免开头噪声 / 计数偏差
    int16_t discard[kFrameSamples];
    for (int i = 0; i < 3; ++i) {
        read_pcm(discard, kFrameSamples);
    }

    int total = 0;
    int16_t frame[kFrameSamples];
    while (boot0_pressed() && total < kMaxSamples) {
        int n = read_pcm(frame, std::min(kFrameSamples, kMaxSamples - total));
        if (n <= 0) {
            continue;
        }
        std::memcpy(s_pcm + total, frame, n * sizeof(int16_t));
        total += n;
    }
    ESP_ERROR_CHECK(i2s_channel_disable(s_rx));
    return total;
}

void write_silence(int frames)
{
    for (int i = 0; i < frames; ++i) {
        write_pcm(nullptr, kFrameSamples);
    }
}

void play_pcm_buf(const int16_t *src, int samples)
{
    if (samples <= 0 || !src) {
        return;
    }
    // 先跑静音时钟再开功放。播完再送一段静音，把 DMA（6×240 样点）里的尾音放完，然后关断。
    ESP_ERROR_CHECK(i2s_channel_enable(s_tx));
    write_silence(1);
    set_spk_amp(true);
    vTaskDelay(pdMS_TO_TICKS(20));
    for (int off = 0; off < samples; off += kFrameSamples) {
        int n = std::min(kFrameSamples, samples - off);
        write_pcm(src + off, n);
    }
    write_silence(5);
    set_spk_amp(false);
    ESP_ERROR_CHECK(i2s_channel_disable(s_tx));
}

void play_pcm(int samples)
{
    play_pcm_buf(s_pcm, samples);
}

void play_embedded_wav()
{
    WavPcm wav;
    const size_t size = static_cast<size_t>(test_wav_end - test_wav_start);
    if (!parse_wav(test_wav_start, size, &wav)) {
        ESP_LOGE(TAG, "内嵌 WAV 无效");
        return;
    }
    if (wav.rate != board::kAudioSampleRate) {
        ESP_LOGE(TAG, "WAV 采样率 %d，需要 %d", wav.rate, board::kAudioSampleRate);
        return;
    }

    s_state.store(AudioState::PlayingWav);
    ESP_LOGI(TAG, "播放内嵌 WAV：%d samples / %d Hz / %d ch（%.2fs）", wav.samples, wav.rate,
             wav.channels, wav.samples / static_cast<float>(wav.rate));

    int16_t frame[kFrameSamples];
    ESP_ERROR_CHECK(i2s_channel_enable(s_tx));
    write_silence(1);
    set_spk_amp(true);
    vTaskDelay(pdMS_TO_TICKS(20));
    for (int off = 0; off < wav.samples; off += kFrameSamples) {
        const int n = std::min(kFrameSamples, wav.samples - off);
        for (int i = 0; i < n; ++i) {
            const uint8_t *p = wav.data + static_cast<size_t>(off + i) * wav.channels * 2u;
            if (wav.channels >= 2) {
                const int32_t l = static_cast<int16_t>(rd16(p));
                const int32_t r = static_cast<int16_t>(rd16(p + 2));
                frame[i] = static_cast<int16_t>((l + r) / 2);
            } else {
                frame[i] = static_cast<int16_t>(rd16(p));
            }
        }
        write_pcm(frame, n);
    }
    write_silence(5);
    set_spk_amp(false);
    ESP_ERROR_CHECK(i2s_channel_disable(s_tx));
    ESP_LOGI(TAG, "WAV 播放结束");
    s_state.store(AudioState::Idle);
}

void wav_task(void *)
{
    if (xSemaphoreTake(s_lock, pdMS_TO_TICKS(50)) != pdTRUE) {
        ESP_LOGW(TAG, "音频忙，跳过 WAV");
        s_wav_pending.store(false);
        vTaskDelete(nullptr);
        return;
    }
    play_embedded_wav();
    xSemaphoreGive(s_lock);
    s_wav_pending.store(false);
    vTaskDelete(nullptr);
}

void loop_task(void *)
{
    ESP_LOGI(TAG, "按住 BOOT0(IO0) 录音，松开播放（最长 %ds @ %dHz）", kMaxSeconds,
             board::kAudioSampleRate);
    while (true) {
        while (!boot0_pressed()) {
            vTaskDelay(pdMS_TO_TICKS(20));
        }
        vTaskDelay(pdMS_TO_TICKS(30));
        if (!boot0_pressed()) {
            continue;
        }
        if (xSemaphoreTake(s_lock, pdMS_TO_TICKS(20)) != pdTRUE) {
            // WAV 播放中：等到松开，避免松手被当成一次新的录音
            while (boot0_pressed()) {
                vTaskDelay(pdMS_TO_TICKS(20));
            }
            continue;
        }
        if (!boot0_pressed()) {
            xSemaphoreGive(s_lock);
            continue;
        }

        ESP_LOGI(TAG, "录音中…");
        s_state.store(AudioState::Recording);
        const int64_t t0 = esp_timer_get_time();
        int n = record_while_pressed();
        const float wall_s = (esp_timer_get_time() - t0) / 1e6f;
        const float pcm_s = n / static_cast<float>(board::kAudioSampleRate);
        ESP_LOGI(TAG, "录到 %d samples，PCM %.2fs / 墙钟 %.2fs（比值 %.2f）", n, pcm_s, wall_s,
                 wall_s > 0.001f ? pcm_s / wall_s : 0.f);

        s_state.store(AudioState::Playing);
        play_pcm(n);
        ESP_LOGI(TAG, "播放结束");
        s_state.store(AudioState::Idle);
        xSemaphoreGive(s_lock);

        while (boot0_pressed()) {
            vTaskDelay(pdMS_TO_TICKS(20));
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

} // namespace

namespace AudioLoopback {

esp_err_t start()
{
    ESP_RETURN_ON_ERROR(init_boot0(), TAG, "boot0");
    ESP_RETURN_ON_ERROR(init_spk_amp(), TAG, "amp");
    ESP_RETURN_ON_ERROR(init_i2s(), TAG, "i2s");

    s_lock = xSemaphoreCreateMutex();
    if (!s_lock) {
        return ESP_ERR_NO_MEM;
    }

    s_pcm = static_cast<int16_t *>(
        heap_caps_malloc(kMaxSamples * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!s_pcm) {
        s_pcm = static_cast<int16_t *>(malloc(kMaxSamples * sizeof(int16_t)));
    }
    if (!s_pcm) {
        ESP_LOGE(TAG, "PCM 缓冲分配失败");
        return ESP_ERR_NO_MEM;
    }

    WavPcm wav;
    const size_t size = static_cast<size_t>(test_wav_end - test_wav_start);
    if (parse_wav(test_wav_start, size, &wav)) {
        ESP_LOGI(TAG, "内嵌 test.wav %u bytes，%d Hz / %d ch / %.2fs", static_cast<unsigned>(size),
                 wav.rate, wav.channels, wav.samples / static_cast<float>(wav.rate));
    } else {
        ESP_LOGW(TAG, "内嵌 test.wav 无法解析");
    }

    // 优先级高于默认 Wi-Fi/HTTP，避免录音时 DMA 溢出丢样（听起来会「加速」）
    BaseType_t ok = xTaskCreate(loop_task, "audio_loop", 4096, nullptr, 10, nullptr);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

esp_err_t playEmbeddedWav()
{
    bool expected = false;
    if (!s_wav_pending.compare_exchange_strong(expected, true)) {
        return ESP_ERR_INVALID_STATE;
    }
    if (s_state.load() != AudioState::Idle) {
        s_wav_pending.store(false);
        return ESP_ERR_INVALID_STATE;
    }
    BaseType_t ok = xTaskCreate(wav_task, "wav_play", 4096, nullptr, 9, nullptr);
    if (ok != pdPASS) {
        s_wav_pending.store(false);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

const char *stateName()
{
    switch (s_state.load()) {
    case AudioState::Recording:
        return "recording";
    case AudioState::Playing:
        return "playing";
    case AudioState::PlayingWav:
        return "playing_wav";
    default:
        return "idle";
    }
}

} // namespace AudioLoopback
