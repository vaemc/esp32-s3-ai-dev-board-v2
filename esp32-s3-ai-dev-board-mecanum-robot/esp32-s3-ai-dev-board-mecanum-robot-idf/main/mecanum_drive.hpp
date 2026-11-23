#pragma once

#include "esp_err.h"
#include <cstdint>

// 方向命名与 GeneraCarControlApp / 参考网页一致
enum class DriveDirection : uint8_t {
    kStop = 0,
    kForward,
    kBackward,
    kLeft,
    kRight,
    kForwardLeft,
    kForwardRight,
    kBackwardLeft,
    kBackwardRight,
    kClockwise,
    kCounterclockwise,
};

class MecanumDrive {
public:
    static MecanumDrive &instance();

    esp_err_t init();
    bool applyDirectionName(const char *name);
    void apply(DriveDirection direction);
    void stop();
    void feedWatchdog(); // 任意方向指令后刷新；看门狗超时自动 stop
    DriveDirection current() const { return current_; }
    const char *currentName() const;

    static bool parseDirectionName(const char *name, DriveDirection &out);
    static const char *toName(DriveDirection direction);

private:
    MecanumDrive() = default;

    void driveMotors(int8_t fl, int8_t fr, int8_t bl, int8_t br);
    static void watchdogTask(void *arg);

    DriveDirection current_ = DriveDirection::kStop;
    volatile uint32_t last_cmd_ms_ = 0;
    bool ready_ = false;
};
