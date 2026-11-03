#include "motor_driver.hpp"

#include "esp_log.h"
#include <algorithm>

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
        {board::kMotorAIn1, board::kMotorAIn2, LEDC_CHANNEL_0},
        {board::kMotorBIn1, board::kMotorBIn2, LEDC_CHANNEL_1},
        {board::kMotorCIn1, board::kMotorCIn2, LEDC_CHANNEL_2},
        {board::kMotorDIn1, board::kMotorDIn2, LEDC_CHANNEL_3},
    }};
    pwm_bound_.fill(GPIO_NUM_NC);

    ledc_timer_config_t timer = {};
    timer.speed_mode = LEDC_LOW_SPEED_MODE;
    timer.duty_resolution = static_cast<ledc_timer_bit_t>(kDutyResBits);
    timer.timer_num = LEDC_TIMER_0;
    timer.freq_hz = kPwmFreqHz;
    timer.clk_cfg = LEDC_AUTO_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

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
    ESP_LOGI(TAG, "motors ready: digital GPIO + separate PWM (%d Hz)", kPwmFreqHz);
    return ESP_OK;
}

void MotorDriver::pinsToGpioLow(size_t index)
{
    const auto &m = motors_[index];
    // Detach any previous LEDC binding so pins are real GPIO again
    if (pwm_bound_[index] != GPIO_NUM_NC) {
        ledc_stop(LEDC_LOW_SPEED_MODE, m.pwm_ch, 0);
        pwm_bound_[index] = GPIO_NUM_NC;
    }
    gpio_reset_pin(m.in1);
    gpio_reset_pin(m.in2);
    gpio_set_direction(m.in1, GPIO_MODE_OUTPUT);
    gpio_set_direction(m.in2, GPIO_MODE_OUTPUT);
    gpio_set_level(m.in1, 0);
    gpio_set_level(m.in2, 0);
}

void MotorDriver::applyDigital(size_t index)
{
    pinsToGpioLow(index);
    const auto &m = motors_[index];
    const auto &s = state_[index];

    if (s.dir == Dir::Forward) {
        gpio_set_level(m.in1, 1);
        gpio_set_level(m.in2, 0);
        ESP_LOGI(TAG, "M%u digital FWD  IN1=1 IN2=0", static_cast<unsigned>(index));
    } else if (s.dir == Dir::Reverse) {
        gpio_set_level(m.in1, 0);
        gpio_set_level(m.in2, 1);
        ESP_LOGI(TAG, "M%u digital REV  IN1=0 IN2=1", static_cast<unsigned>(index));
    } else {
        ESP_LOGI(TAG, "M%u digital STOP IN1=0 IN2=0", static_cast<unsigned>(index));
    }
}

void MotorDriver::bindPwmPin(size_t index, gpio_num_t pin, uint32_t duty)
{
    const auto &m = motors_[index];
    ledc_channel_config_t cfg = {};
    cfg.speed_mode = LEDC_LOW_SPEED_MODE;
    cfg.channel = m.pwm_ch;
    cfg.timer_sel = LEDC_TIMER_0;
    cfg.gpio_num = pin;
    cfg.duty = duty;
    cfg.hpoint = 0;
    ESP_ERROR_CHECK(ledc_channel_config(&cfg));
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, m.pwm_ch, duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, m.pwm_ch));
    pwm_bound_[index] = pin;
}

void MotorDriver::applyPwm(size_t index)
{
    pinsToGpioLow(index);
    const auto &m = motors_[index];
    const auto &s = state_[index];

    if (s.dir == Dir::Stop || s.speed == 0) {
        ESP_LOGI(TAG, "M%u pwm STOP", static_cast<unsigned>(index));
        return;
    }

    const uint32_t duty = (static_cast<uint32_t>(s.speed) * kDutyMax) / 100;
    if (s.dir == Dir::Forward) {
        gpio_set_level(m.in2, 0); // held low
        bindPwmPin(index, m.in1, duty);
        ESP_LOGI(TAG, "M%u pwm FWD  IN1=PWM(%u%%) IN2=0", static_cast<unsigned>(index),
                 s.speed);
    } else {
        gpio_set_level(m.in1, 0);
        bindPwmPin(index, m.in2, duty);
        ESP_LOGI(TAG, "M%u pwm REV  IN1=0 IN2=PWM(%u%%)", static_cast<unsigned>(index),
                 s.speed);
    }
}

esp_err_t MotorDriver::setDigital(size_t index, Dir dir)
{
    if (!ready_ || index >= board::kMotorCount) {
        return ESP_ERR_INVALID_ARG;
    }
    state_[index] = {Mode::Digital, dir, 0};
    applyDigital(index);
    return ESP_OK;
}

esp_err_t MotorDriver::setPwm(size_t index, Dir dir, uint8_t speed_percent)
{
    if (!ready_ || index >= board::kMotorCount) {
        return ESP_ERR_INVALID_ARG;
    }
    speed_percent = std::min<uint8_t>(speed_percent, 100);
    if (dir == Dir::Stop) {
        speed_percent = 0;
    }
    state_[index] = {Mode::Pwm, dir, speed_percent};
    applyPwm(index);
    return ESP_OK;
}

esp_err_t MotorDriver::stop(size_t index)
{
    return setDigital(index, Dir::Stop);
}

esp_err_t MotorDriver::stopAll()
{
    for (size_t i = 0; i < board::kMotorCount; ++i) {
        stop(i);
    }
    return ESP_OK;
}

MotorDriver::State MotorDriver::get(size_t index) const
{
    if (index >= board::kMotorCount) {
        return {};
    }
    return state_[index];
}
