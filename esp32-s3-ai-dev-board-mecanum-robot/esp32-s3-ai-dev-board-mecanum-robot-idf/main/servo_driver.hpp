#pragma once

#include "board_pins.hpp"
#include "driver/mcpwm_prelude.h"
#include "esp_err.h"

// 单路舵机：GPIO38，MCPWM 50 Hz，500–2500 µs ↔ 0–180°
class ServoDriver {
public:
    static ServoDriver &instance();

    esp_err_t init();
    esp_err_t setAngle(int angle_deg); // 0..180
    int getAngle() const { return angle_; }
    esp_err_t center();

private:
    ServoDriver() = default;

    static constexpr uint32_t kTimebaseHz = 1000000;
    static constexpr uint32_t kPeriodUs = 20000;
    static constexpr uint32_t kPulseMinUs = 500;
    static constexpr uint32_t kPulseMaxUs = 2500;
    static constexpr int kAngleMin = 0;
    static constexpr int kAngleMax = 180;

    bool ready_ = false;
    int angle_ = board::kServoDefaultAngle;
    mcpwm_timer_handle_t timer_ = nullptr;
    mcpwm_oper_handle_t oper_ = nullptr;
    mcpwm_cmpr_handle_t comparator_ = nullptr;
    mcpwm_gen_handle_t generator_ = nullptr;

    static uint32_t angleToPulse(int angle);
};
