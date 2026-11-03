#pragma once

#include "board_pins.hpp"
#include "driver/mcpwm_prelude.h"
#include "esp_err.h"
#include <array>
#include <cstdint>

// 50 Hz hobby servos via MCPWM (group 0 + group 1)
class ServoDriver {
public:
    static ServoDriver &instance();

    esp_err_t init();
    esp_err_t setAngle(size_t index, int angle_deg); // 0..180
    int getAngle(size_t index) const;
    esp_err_t centerAll();

private:
    ServoDriver() = default;

    static constexpr uint32_t kTimebaseHz = 1000000; // 1 us/tick
    static constexpr uint32_t kPeriodUs = 20000;     // 20 ms → 50 Hz
    static constexpr uint32_t kPulseMinUs = 500;
    static constexpr uint32_t kPulseMaxUs = 2500;
    static constexpr int kAngleMin = 0;
    static constexpr int kAngleMax = 180;

    struct Slot {
        mcpwm_cmpr_handle_t comparator = nullptr;
        mcpwm_gen_handle_t generator = nullptr;
        int angle = 90;
    };

    bool ready_ = false;
    mcpwm_timer_handle_t timer0_ = nullptr;
    mcpwm_timer_handle_t timer1_ = nullptr;
    std::array<mcpwm_oper_handle_t, 6> operators_{};
    std::array<Slot, board::kServoCount> slots_{};

    static uint32_t angleToPulse(int angle);
    esp_err_t setupOperator(int group_id, size_t oper_slot, mcpwm_timer_handle_t timer);
    esp_err_t attachServo(size_t index, mcpwm_oper_handle_t oper, gpio_num_t gpio);
};
