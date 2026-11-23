#include "servo_driver.hpp"

#include "esp_log.h"
#include <algorithm>

namespace {
constexpr const char *TAG = "ServoDriver";
} // namespace

ServoDriver &ServoDriver::instance()
{
    static ServoDriver inst;
    return inst;
}

uint32_t ServoDriver::angleToPulse(int angle)
{
    angle = std::clamp(angle, kAngleMin, kAngleMax);
    return kPulseMinUs +
           static_cast<uint32_t>(angle - kAngleMin) * (kPulseMaxUs - kPulseMinUs) /
               (kAngleMax - kAngleMin);
}

esp_err_t ServoDriver::init()
{
    if (ready_) {
        return ESP_OK;
    }

    mcpwm_timer_config_t timer_cfg = {};
    timer_cfg.group_id = 0;
    timer_cfg.clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT;
    timer_cfg.resolution_hz = kTimebaseHz;
    timer_cfg.period_ticks = kPeriodUs;
    timer_cfg.count_mode = MCPWM_TIMER_COUNT_MODE_UP;
    ESP_ERROR_CHECK(mcpwm_new_timer(&timer_cfg, &timer_));

    mcpwm_operator_config_t oper_cfg = {};
    oper_cfg.group_id = 0;
    ESP_ERROR_CHECK(mcpwm_new_operator(&oper_cfg, &oper_));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(oper_, timer_));

    mcpwm_comparator_config_t cmp_cfg = {};
    cmp_cfg.flags.update_cmp_on_tez = true;
    ESP_ERROR_CHECK(mcpwm_new_comparator(oper_, &cmp_cfg, &comparator_));

    mcpwm_generator_config_t gen_cfg = {};
    gen_cfg.gen_gpio_num = board::kServoPin;
    ESP_ERROR_CHECK(mcpwm_new_generator(oper_, &gen_cfg, &generator_));

    const int physical =
        board::kServoInvert ? (kAngleMax - angle_) : angle_;
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_, angleToPulse(physical)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(
        generator_, MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY,
                                                 MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(
        generator_,
        MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, comparator_, MCPWM_GEN_ACTION_LOW)));

    ESP_ERROR_CHECK(mcpwm_timer_enable(timer_));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer_, MCPWM_TIMER_START_NO_STOP));

    ready_ = true;
    ESP_LOGI(TAG, "gimbal GPIO%d ready (logical %d°, invert=%d)", static_cast<int>(board::kServoPin),
             angle_, static_cast<int>(board::kServoInvert));
    return ESP_OK;
}

esp_err_t ServoDriver::setAngle(int angle_deg)
{
    if (!ready_) {
        return ESP_ERR_INVALID_STATE;
    }
    angle_deg = std::clamp(angle_deg, kAngleMin, kAngleMax);
    const int physical = board::kServoInvert ? (kAngleMax - angle_deg) : angle_deg;
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_, angleToPulse(physical)));
    angle_ = angle_deg;
    return ESP_OK;
}

esp_err_t ServoDriver::center()
{
    return setAngle(board::kServoDefaultAngle);
}
