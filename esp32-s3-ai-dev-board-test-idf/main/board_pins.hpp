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

} // namespace board
