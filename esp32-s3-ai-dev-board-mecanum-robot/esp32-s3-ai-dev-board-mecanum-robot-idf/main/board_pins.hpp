#pragma once

#include "driver/gpio.h"
#include <cstddef>
#include <cstdint>

// Hardware map — esp32-s3-ai-dev-board mecanum robot
namespace board {

// SoftAP — final SSID = prefix + "-" + MAC 后 3 字节，如 Mecanum-Robot-A1B2C3
inline constexpr const char *kApSsidPrefix = "Mecanum-Robot";
inline constexpr uint8_t kApChannel = 1;
inline constexpr uint8_t kApMaxConn = 4;

// --- 4× DC motors (L9110S IN1/IN2), 俯视车头朝上 ---
//   M1(FL)    M2(FR)
//   M3(BL)    M4(BR)
inline constexpr gpio_num_t kMotorFlIn1 = GPIO_NUM_13;
inline constexpr gpio_num_t kMotorFlIn2 = GPIO_NUM_14;
inline constexpr gpio_num_t kMotorFrIn1 = GPIO_NUM_21;
inline constexpr gpio_num_t kMotorFrIn2 = GPIO_NUM_47;
inline constexpr gpio_num_t kMotorBlIn1 = GPIO_NUM_48;
inline constexpr gpio_num_t kMotorBlIn2 = GPIO_NUM_1;
inline constexpr gpio_num_t kMotorBrIn1 = GPIO_NUM_2;
inline constexpr gpio_num_t kMotorBrIn2 = GPIO_NUM_17;
inline constexpr size_t kMotorCount = 4;

// 业务层“正 = 车体前进”。前后整体反了则四路一起取反；左右轮相对极性仍保持一侧 invert。
inline constexpr bool kMotorFlInvert = true;
inline constexpr bool kMotorFrInvert = false;
inline constexpr bool kMotorBlInvert = true;
inline constexpr bool kMotorBrInvert = false;

// --- 摄像头云台舵机：扩展口通道 7 = GPIO38 ---
inline constexpr gpio_num_t kServoPin = GPIO_NUM_38;
inline constexpr int kServoDefaultAngle = 90;
// 网页逻辑：0°=左、180°=右；硬件左右反了则置 true（输出 180-angle）
inline constexpr bool kServoInvert = true;

// 遥控失联看门狗：超过该时间无方向指令则自动停车（ms）
inline constexpr uint32_t kDriveWatchdogMs = 400;

// USB OTG Host (internal PHY)
inline constexpr gpio_num_t kUsbDm = GPIO_NUM_19;
inline constexpr gpio_num_t kUsbDp = GPIO_NUM_20;
// 摄像头 5V 由 MOS 管开关：GPIO40 高 = 供电，低 = 断电
inline constexpr gpio_num_t kCamPwrPin = GPIO_NUM_40;

} // namespace board
