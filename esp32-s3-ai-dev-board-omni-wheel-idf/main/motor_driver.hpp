#pragma once

#include "board_config.hpp"
#include "driver/gpio.h"
#include "esp_log.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// L9110S + external 10k pull-up to 3V3 (open-drain):
//   1/0 = forward (full on)
//   0/1 = reverse (full on)
//   1/1 = brake / stop
class MotorDriver
{
public:
    static MotorDriver &instance()
    {
        static MotorDriver inst;
        return inst;
    }

    void init()
    {
        if (initialized_)
        {
            return;
        }

        uint64_t mask = 0;
        for (const auto &m : motors_)
        {
            mask |= (1ULL << m.pin_a) | (1ULL << m.pin_b);
            gpio_set_level(m.pin_a, 1);
            gpio_set_level(m.pin_b, 1);
        }

        gpio_config_t io = {};
        io.pin_bit_mask = mask;
        io.mode = GPIO_MODE_OUTPUT_OD;
        io.pull_up_en = GPIO_PULLUP_DISABLE;
        io.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io.intr_type = GPIO_INTR_DISABLE;
        ESP_ERROR_CHECK(gpio_config(&io));

        stopAll();
        initialized_ = true;
        ESP_LOGI(TAG, "3-wheel L9110S digital drive ready (Motor4 unused)");
    }

    // speed: -1..1 — only sign matters (full high/low drive)
    void setWheel(size_t index, float speed)
    {
        if (index >= board::kWheelCount || !initialized_)
        {
            return;
        }
        applySigned(index, std::clamp(speed, -1.f, 1.f));
    }

    void setWheels(const float speeds[board::kWheelCount])
    {
        for (size_t i = 0; i < board::kWheelCount; ++i)
        {
            setWheel(i, speeds[i]);
        }
    }

    void stopAll()
    {
        for (size_t i = 0; i < board::kWheelCount; ++i)
        {
            applySigned(i, 0.f);
        }
    }

    float getWheel(size_t index) const
    {
        if (index >= board::kWheelCount)
        {
            return 0.f;
        }
        return last_[index];
    }

private:
    MotorDriver() = default;

    static constexpr const char *TAG = "MotorDriver";
    static constexpr float kDeadzone = 0.08f;

    struct Pins
    {
        gpio_num_t pin_a;
        gpio_num_t pin_b;
    };

    const std::array<Pins, board::kWheelCount> motors_{{
        {board::kMotor1A, board::kMotor1B},
        {board::kMotor2A, board::kMotor2B},
        {board::kMotor3A, board::kMotor3B},
    }};

    std::array<float, board::kWheelCount> last_{};
    bool initialized_ = false;

    static void drivePins(gpio_num_t a, gpio_num_t b, float speed)
    {
        if (std::fabs(speed) < kDeadzone)
        {
            gpio_set_level(a, 1);
            gpio_set_level(b, 1);
            return;
        }
        if (speed > 0.f)
        {
            gpio_set_level(a, 1);
            gpio_set_level(b, 0);
        }
        else
        {
            gpio_set_level(a, 0);
            gpio_set_level(b, 1);
        }
    }

    void applySigned(size_t index, float speed)
    {
        last_[index] = speed;
        const auto &pins = motors_[index];
        drivePins(pins.pin_a, pins.pin_b, speed);
    }
};
