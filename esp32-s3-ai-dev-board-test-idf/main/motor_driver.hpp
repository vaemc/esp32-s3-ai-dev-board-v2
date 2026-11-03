#pragma once

#include "board_pins.hpp"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include <array>
#include <cstdint>

// Two independent drive modes (do not mix on the same command):
//
// Digital (GPIO high/low):
//   IN1=1 IN2=0 → forward   IN1=0 IN2=1 → reverse   IN1=0 IN2=0 → stop
//
// PWM (one pin held LOW, the other LEDC):
//   IN1=PWM IN2=0 → forward   IN1=0 IN2=PWM → reverse   both LOW → stop
class MotorDriver {
public:
    enum class Mode : uint8_t { Digital = 0, Pwm = 1 };
    enum class Dir : int8_t { Stop = 0, Forward = 1, Reverse = -1 };

    struct State {
        Mode mode = Mode::Digital;
        Dir dir = Dir::Stop;
        uint8_t speed = 0; // PWM only, 0..100 %
    };

    static MotorDriver &instance();

    esp_err_t init();

    // Pure GPIO direction / stop
    esp_err_t setDigital(size_t index, Dir dir);

    // One-low + PWM speed
    esp_err_t setPwm(size_t index, Dir dir, uint8_t speed_percent);

    esp_err_t stop(size_t index);
    esp_err_t stopAll();
    State get(size_t index) const;

private:
    MotorDriver() = default;

    struct MotorPins {
        gpio_num_t in1;
        gpio_num_t in2;
        ledc_channel_t pwm_ch; // one shared channel per motor (rebinding GPIO)
    };

    static constexpr int kPwmFreqHz = 20000;
    static constexpr int kDutyResBits = 10;
    static constexpr int kDutyMax = (1 << kDutyResBits) - 1;

    bool ready_ = false;
    std::array<State, board::kMotorCount> state_{};
    std::array<MotorPins, board::kMotorCount> motors_{};
    std::array<gpio_num_t, board::kMotorCount> pwm_bound_{};

    void pinsToGpioLow(size_t index);
    void applyDigital(size_t index);
    void applyPwm(size_t index);
    void bindPwmPin(size_t index, gpio_num_t pin, uint32_t duty);
};
