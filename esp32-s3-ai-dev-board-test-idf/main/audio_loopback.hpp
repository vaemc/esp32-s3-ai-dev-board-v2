#pragma once

#include "esp_err.h"

// 按住 BOOT0(IO0) 录音，松开播放。网页可播放固件内嵌的 16 kHz WAV。
// 引脚与 I2S 时序对齐 xiaozhi NoAudioCodecSimplex。
namespace AudioLoopback {
esp_err_t start();
// 异步播放内嵌 WAV；正在录音/播放时返回 ESP_ERR_INVALID_STATE。
esp_err_t playEmbeddedWav();
// idle / recording / playing / playing_wav
const char *stateName();
}
