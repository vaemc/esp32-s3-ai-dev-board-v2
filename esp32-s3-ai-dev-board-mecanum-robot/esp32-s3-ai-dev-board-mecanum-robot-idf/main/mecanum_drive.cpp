#include "mecanum_drive.hpp"
#include "board_pins.hpp"
#include "motor_driver.hpp"

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <cstring>

namespace {
constexpr const char *TAG = "MecanumDrive";

uint32_t nowMs()
{
    return static_cast<uint32_t>(esp_timer_get_time() / 1000ULL);
}
} // namespace

MecanumDrive &MecanumDrive::instance()
{
    static MecanumDrive inst;
    return inst;
}

esp_err_t MecanumDrive::init()
{
    if (ready_) {
        return ESP_OK;
    }
    ESP_ERROR_CHECK(MotorDriver::instance().init());
    stop();
    last_cmd_ms_ = nowMs();
    xTaskCreate(watchdogTask, "drive_wd", 2048, this, 5, nullptr);
    ready_ = true;
    ESP_LOGI(TAG, "mecanum kinematics ready (watchdog %lu ms)",
             static_cast<unsigned long>(board::kDriveWatchdogMs));
    return ESP_OK;
}

void MecanumDrive::driveMotors(int8_t fl, int8_t fr, int8_t bl, int8_t br)
{
    auto &m = MotorDriver::instance();
    m.setSigned(MotorDriver::Wheel::Fl, fl);
    m.setSigned(MotorDriver::Wheel::Fr, fr);
    m.setSigned(MotorDriver::Wheel::Bl, bl);
    m.setSigned(MotorDriver::Wheel::Br, br);
}

void MecanumDrive::stop()
{
    MotorDriver::instance().stopAll();
    current_ = DriveDirection::kStop;
}

void MecanumDrive::feedWatchdog()
{
    last_cmd_ms_ = nowMs();
}

void MecanumDrive::apply(DriveDirection direction)
{
    current_ = direction;
    feedWatchdog();

    switch (direction) {
    case DriveDirection::kForward:
        driveMotors(+1, +1, +1, +1);
        break;
    case DriveDirection::kBackward:
        driveMotors(-1, -1, -1, -1);
        break;
    case DriveDirection::kLeft:
        driveMotors(-1, +1, +1, -1);
        break;
    case DriveDirection::kRight:
        driveMotors(+1, -1, -1, +1);
        break;
    case DriveDirection::kForwardLeft:
        driveMotors(0, +1, +1, 0);
        break;
    case DriveDirection::kForwardRight:
        driveMotors(+1, 0, 0, +1);
        break;
    case DriveDirection::kBackwardLeft:
        driveMotors(-1, 0, 0, -1);
        break;
    case DriveDirection::kBackwardRight:
        driveMotors(0, -1, -1, 0);
        break;
    case DriveDirection::kClockwise:
        driveMotors(+1, -1, +1, -1);
        break;
    case DriveDirection::kCounterclockwise:
        driveMotors(-1, +1, -1, +1);
        break;
    case DriveDirection::kStop:
    default:
        stop();
        break;
    }
}

bool MecanumDrive::parseDirectionName(const char *name, DriveDirection &out)
{
    if (!name) {
        return false;
    }
    if (std::strcmp(name, "forward") == 0) {
        out = DriveDirection::kForward;
    } else if (std::strcmp(name, "backward") == 0) {
        out = DriveDirection::kBackward;
    } else if (std::strcmp(name, "left") == 0) {
        out = DriveDirection::kLeft;
    } else if (std::strcmp(name, "right") == 0) {
        out = DriveDirection::kRight;
    } else if (std::strcmp(name, "forwardLeft") == 0) {
        out = DriveDirection::kForwardLeft;
    } else if (std::strcmp(name, "forwardRight") == 0) {
        out = DriveDirection::kForwardRight;
    } else if (std::strcmp(name, "backwardLeft") == 0) {
        out = DriveDirection::kBackwardLeft;
    } else if (std::strcmp(name, "backwardRight") == 0) {
        out = DriveDirection::kBackwardRight;
    } else if (std::strcmp(name, "clockwise") == 0) {
        out = DriveDirection::kClockwise;
    } else if (std::strcmp(name, "counterclockwise") == 0) {
        out = DriveDirection::kCounterclockwise;
    } else if (std::strcmp(name, "stop") == 0) {
        out = DriveDirection::kStop;
    } else {
        return false;
    }
    return true;
}

bool MecanumDrive::applyDirectionName(const char *name)
{
    DriveDirection direction;
    if (!parseDirectionName(name, direction)) {
        return false;
    }
    apply(direction);
    return true;
}

const char *MecanumDrive::toName(DriveDirection direction)
{
    switch (direction) {
    case DriveDirection::kForward:
        return "forward";
    case DriveDirection::kBackward:
        return "backward";
    case DriveDirection::kLeft:
        return "left";
    case DriveDirection::kRight:
        return "right";
    case DriveDirection::kForwardLeft:
        return "forwardLeft";
    case DriveDirection::kForwardRight:
        return "forwardRight";
    case DriveDirection::kBackwardLeft:
        return "backwardLeft";
    case DriveDirection::kBackwardRight:
        return "backwardRight";
    case DriveDirection::kClockwise:
        return "clockwise";
    case DriveDirection::kCounterclockwise:
        return "counterclockwise";
    case DriveDirection::kStop:
    default:
        return "stop";
    }
}

const char *MecanumDrive::currentName() const
{
    return toName(current_);
}

void MecanumDrive::watchdogTask(void *arg)
{
    auto *self = static_cast<MecanumDrive *>(arg);
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(50));
        if (self->current_ == DriveDirection::kStop) {
            continue;
        }
        const uint32_t age = nowMs() - self->last_cmd_ms_;
        if (age > board::kDriveWatchdogMs) {
            ESP_LOGW(TAG, "watchdog stop (idle %lu ms)", static_cast<unsigned long>(age));
            self->stop();
        }
    }
}
