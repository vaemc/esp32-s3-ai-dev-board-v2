#pragma once

#include "esp_err.h"

// 按住 BOOT0(IO0) 录音，松开播放。引脚与 I2S 时序对齐 xiaozhi NoAudioCodecSimplex。
namespace AudioLoopback {
esp_err_t start();
}
