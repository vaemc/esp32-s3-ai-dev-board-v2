#pragma once

#include "driver/gpio.h"
#include "esp_log.h"
#include <array>
#include <cstdint>

enum class MotorDirection : uint8_t
{
    Stop = 0,
    Forward,
    Reverse,
};

struct MotorPins
{
    gpio_num_t pin_a;
    gpio_num_t pin_b;
};

class MotorDriver
{
public:
    static constexpr size_t kMotorCount = 4;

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
        }

        gpio_config_t io = {};
        io.pin_bit_mask = mask;
        io.mode = GPIO_MODE_OUTPUT;
        io.pull_up_en = GPIO_PULLUP_DISABLE;
        io.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io.intr_type = GPIO_INTR_DISABLE;
        ESP_ERROR_CHECK(gpio_config(&io));

        for (size_t i = 0; i < kMotorCount; ++i)
        {
            applyDirection(i, MotorDirection::Stop);
        }

        initialized_ = true;
        ESP_LOGI(TAG, "Motors initialized (4x H-bridge GPIO)");
    }

    bool setMotor(size_t index, MotorDirection dir)
    {
        if (index >= kMotorCount)
        {
            return false;
        }
        applyDirection(index, dir);
        return true;
    }

    void setAll(MotorDirection dir)
    {
        for (size_t i = 0; i < kMotorCount; ++i)
        {
            applyDirection(i, dir);
        }
    }

    MotorDirection getMotor(size_t index) const
    {
        if (index >= kMotorCount)
        {
            return MotorDirection::Stop;
        }
        return directions_[index];
    }

    static const char *directionName(MotorDirection dir)
    {
        switch (dir)
        {
        case MotorDirection::Forward:
            return "forward";
        case MotorDirection::Reverse:
            return "reverse";
        case MotorDirection::Stop:
        default:
            return "stop";
        }
    }

private:
    MotorDriver() = default;

    static constexpr const char *TAG = "MotorDriver";

    // Motor1: 13/14, Motor2: 21/47, Motor3: 48/1, Motor4: 2/38
    const std::array<MotorPins, kMotorCount> motors_{{
        {GPIO_NUM_13, GPIO_NUM_14},
        {GPIO_NUM_21, GPIO_NUM_47},
        {GPIO_NUM_48, GPIO_NUM_1},
        {GPIO_NUM_2, GPIO_NUM_38},
    }};

    std::array<MotorDirection, kMotorCount> directions_{};
    bool initialized_ = false;

    static void drivePins(gpio_num_t a, gpio_num_t b, MotorDirection dir)
    {
        switch (dir)
        {
        case MotorDirection::Forward:
            gpio_set_level(a, 1);
            gpio_set_level(b, 0);
            break;
        case MotorDirection::Reverse:
            gpio_set_level(a, 0);
            gpio_set_level(b, 1);
            break;
        case MotorDirection::Stop:
        default:
            gpio_set_level(a, 0);
            gpio_set_level(b, 0);
            break;
        }
    }

    void applyDirection(size_t index, MotorDirection dir)
    {
        const auto &pins = motors_[index];
        drivePins(pins.pin_a, pins.pin_b, dir);
        directions_[index] = dir;
        ESP_LOGI(TAG, "Motor %u -> %s", static_cast<unsigned>(index + 1), directionName(dir));
    }
};
