#pragma once

#include "driver/gpio.h"
#include <cstddef>

// Hardware map — esp32-s3-ai-dev-board comprehensive demo
namespace board {

// SoftAP — final SSID = prefix + "-" + MAC 后 3 字节十六进制，如 ESP32-S3-AI-Board-A1B2C3
inline constexpr const char *kApSsidPrefix = "ESP32-S3-AI-Board";
inline constexpr uint8_t kApChannel = 1;
inline constexpr uint8_t kApMaxConn = 4;

// --- 4× DC motors (IN1/IN2): both LOW = stop; one LOW + PWM = speed ---
inline constexpr gpio_num_t kMotorAIn1 = GPIO_NUM_13;
inline constexpr gpio_num_t kMotorAIn2 = GPIO_NUM_14;
inline constexpr gpio_num_t kMotorBIn1 = GPIO_NUM_21;
inline constexpr gpio_num_t kMotorBIn2 = GPIO_NUM_47;
inline constexpr gpio_num_t kMotorCIn1 = GPIO_NUM_48;
inline constexpr gpio_num_t kMotorCIn2 = GPIO_NUM_1;
inline constexpr gpio_num_t kMotorDIn1 = GPIO_NUM_2;
inline constexpr gpio_num_t kMotorDIn2 = GPIO_NUM_17;
inline constexpr size_t kMotorCount = 4;

// --- 7× servos ---
inline constexpr gpio_num_t kServoPins[] = {
    GPIO_NUM_4, GPIO_NUM_5, GPIO_NUM_6, GPIO_NUM_7,
    GPIO_NUM_15, GPIO_NUM_16, GPIO_NUM_38,
};
inline constexpr size_t kServoCount = sizeof(kServoPins) / sizeof(kServoPins[0]);

// USB OTG Host (internal PHY)
inline constexpr gpio_num_t kUsbDm = GPIO_NUM_19;
inline constexpr gpio_num_t kUsbDp = GPIO_NUM_20;
// 摄像头 5V 由 MOS 管开关：GPIO40 高 = 供电，低 = 断电
inline constexpr gpio_num_t kCamPwrPin = GPIO_NUM_40;

// BOOT0 键（IO0，板载上拉，按下为低）
inline constexpr gpio_num_t kBoot0 = GPIO_NUM_0;

// --- WS2812B 灯珠 ×2（单线串接，RMT 输出）---
inline constexpr gpio_num_t kLedWs2812Pin = GPIO_NUM_39;
inline constexpr size_t kLedCount = 2;

// 麦克风 / 扬声器（与 xiaozhi 板级一致：simplex I2S）
inline constexpr gpio_num_t kMicDin = GPIO_NUM_18;   // MIC_I2S_SD
inline constexpr gpio_num_t kMicSck = GPIO_NUM_8;    // MIC_I2S_SCK
inline constexpr gpio_num_t kMicWs = GPIO_NUM_3;     // MIC_I2S_WS
inline constexpr gpio_num_t kSpkDout = GPIO_NUM_9;   // SPK_I2S_DOUT
inline constexpr gpio_num_t kSpkBclk = GPIO_NUM_10;  // SPK_I2S_BCLK
inline constexpr gpio_num_t kSpkLrck = GPIO_NUM_11;  // SPK_I2S_LRC
inline constexpr gpio_num_t kSpkCtrl = GPIO_NUM_12;  // NS4168 CTRL：播放拉高（右声道），空闲输出低（关断）

inline constexpr int kAudioSampleRate = 16000;

} // namespace board
