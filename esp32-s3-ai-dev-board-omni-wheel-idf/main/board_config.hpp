#pragma once

#include "driver/gpio.h"
#include <cstddef>

// Hardware map for esp32-s3-ai-dev-board
// Motors: from esp32-s3-ai-dev-board-idf (L9110S, external 10k pull-up)
// Speaker: from xiaozhi-esp32 board config (NS4168)

namespace board {

// --- 3-wheel omni drive (Motor4 GPIO2/38 intentionally unused) ---
inline constexpr gpio_num_t kMotor1A = GPIO_NUM_13;
inline constexpr gpio_num_t kMotor1B = GPIO_NUM_14;
inline constexpr gpio_num_t kMotor2A = GPIO_NUM_21;
inline constexpr gpio_num_t kMotor2B = GPIO_NUM_47;
inline constexpr gpio_num_t kMotor3A = GPIO_NUM_48;
inline constexpr gpio_num_t kMotor3B = GPIO_NUM_1;

inline constexpr size_t kWheelCount = 3;

// --- I2S speaker (NS4168) ---
inline constexpr gpio_num_t kSpkDout = GPIO_NUM_9;
inline constexpr gpio_num_t kSpkBclk = GPIO_NUM_10;
inline constexpr gpio_num_t kSpkLrck = GPIO_NUM_11;
inline constexpr gpio_num_t kSpkCtrl = GPIO_NUM_12; // 3.3V => right channel

inline constexpr int kAudioSampleRate = 16000;
inline constexpr int kAudioBits = 16;

} // namespace board
