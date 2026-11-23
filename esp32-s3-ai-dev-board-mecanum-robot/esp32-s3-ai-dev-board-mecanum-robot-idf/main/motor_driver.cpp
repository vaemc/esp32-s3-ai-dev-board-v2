#include "motor_driver.hpp"

#include "esp_log.h"

namespace {
constexpr const char *TAG = "MotorDriver";
} // namespace

MotorDriver &MotorDriver::instance()
{
    static MotorDriver inst;
    return inst;
}

esp_err_t MotorDriver::init()
{
    if (ready_) {
        return ESP_OK;
    }

    motors_ = {{
        {board::kMotorFlIn1, board::kMotorFlIn2, board::kMotorFlInvert},
        {board::kMotorFrIn1, board::kMotorFrIn2, board::kMotorFrInvert},
        {board::kMotorBlIn1, board::kMotorBlIn2, board::kMotorBlInvert},
        {board::kMotorBrIn1, board::kMotorBrIn2, board::kMotorBrInvert},
    }};
    state_.fill(Dir::Stop);

    uint64_t mask = 0;
    for (const auto &m : motors_) {
        mask |= (1ULL << m.in1) | (1ULL << m.in2);
    }
    gpio_config_t io = {};
    io.pin_bit_mask = mask;
    io.mode = GPIO_MODE_OUTPUT;
    io.pull_up_en = GPIO_PULLUP_DISABLE;
    io.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io.intr_type = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&io));

    ready_ = true;
    stopAll();
    ESP_LOGI(TAG, "4× L9110S digital drivers ready");
    return ESP_OK;
}

void MotorDriver::apply(size_t index)
{
    const auto &m = motors_[index];
    Dir dir = state_[index];
    if (m.invert && dir != Dir::Stop) {
        dir = (dir == Dir::Forward) ? Dir::Reverse : Dir::Forward;
    }

    if (dir == Dir::Forward) {
        gpio_set_level(m.in1, 1);
        gpio_set_level(m.in2, 0);
    } else if (dir == Dir::Reverse) {
        gpio_set_level(m.in1, 0);
        gpio_set_level(m.in2, 1);
    } else {
        gpio_set_level(m.in1, 0);
        gpio_set_level(m.in2, 0);
    }
}

esp_err_t MotorDriver::set(Wheel wheel, Dir dir)
{
    const size_t index = static_cast<size_t>(wheel);
    if (!ready_ || index >= board::kMotorCount) {
        return ESP_ERR_INVALID_ARG;
    }
    state_[index] = dir;
    apply(index);
    return ESP_OK;
}

esp_err_t MotorDriver::setSigned(Wheel wheel, int8_t signed_dir)
{
    Dir dir = Dir::Stop;
    if (signed_dir > 0) {
        dir = Dir::Forward;
    } else if (signed_dir < 0) {
        dir = Dir::Reverse;
    }
    return set(wheel, dir);
}

esp_err_t MotorDriver::stop(Wheel wheel)
{
    return set(wheel, Dir::Stop);
}

esp_err_t MotorDriver::stopAll()
{
    for (size_t i = 0; i < board::kMotorCount; ++i) {
        stop(static_cast<Wheel>(i));
    }
    return ESP_OK;
}

MotorDriver::Dir MotorDriver::get(Wheel wheel) const
{
    const size_t index = static_cast<size_t>(wheel);
    if (index >= board::kMotorCount) {
        return Dir::Stop;
    }
    return state_[index];
}
