#pragma once

#include "board_pins.hpp"
#include "driver/gpio.h"
#include "esp_err.h"
#include <array>
#include <cstdint>

// L9110S 高低电平驱动：
//   IN1=1 IN2=0 → forward   IN1=0 IN2=1 → reverse   IN1=0 IN2=0 → stop
class MotorDriver {
public:
    enum class Dir : int8_t { Stop = 0, Forward = 1, Reverse = -1 };

    enum class Wheel : size_t { Fl = 0, Fr = 1, Bl = 2, Br = 3 };

    static MotorDriver &instance();

    esp_err_t init();
    esp_err_t set(Wheel wheel, Dir dir);
    esp_err_t setSigned(Wheel wheel, int8_t signed_dir); // +1 / 0 / -1，自动套 invert
    esp_err_t stop(Wheel wheel);
    esp_err_t stopAll();
    Dir get(Wheel wheel) const;

private:
    MotorDriver() = default;

    struct MotorPins {
        gpio_num_t in1;
        gpio_num_t in2;
        bool invert;
    };

    bool ready_ = false;
    std::array<Dir, board::kMotorCount> state_{};
    std::array<MotorPins, board::kMotorCount> motors_{};

    void apply(size_t index);
};
