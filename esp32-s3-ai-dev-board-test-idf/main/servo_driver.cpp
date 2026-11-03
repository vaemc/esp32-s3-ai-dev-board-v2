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
           static_cast<uint32_t>(angle - kAngleMin) *
               (kPulseMaxUs - kPulseMinUs) / (kAngleMax - kAngleMin);
}

esp_err_t ServoDriver::setupOperator(int group_id, size_t oper_slot, mcpwm_timer_handle_t timer)
{
    mcpwm_operator_config_t cfg = {};
    cfg.group_id = group_id;
    ESP_ERROR_CHECK(mcpwm_new_operator(&cfg, &operators_[oper_slot]));
    ESP_ERROR_CHECK(mcpwm_operator_connect_timer(operators_[oper_slot], timer));
    return ESP_OK;
}

esp_err_t ServoDriver::attachServo(size_t index, mcpwm_oper_handle_t oper, gpio_num_t gpio)
{
    mcpwm_comparator_config_t cmp_cfg = {};
    cmp_cfg.flags.update_cmp_on_tez = true;
    ESP_ERROR_CHECK(mcpwm_new_comparator(oper, &cmp_cfg, &slots_[index].comparator));

    mcpwm_generator_config_t gen_cfg = {};
    gen_cfg.gen_gpio_num = gpio;
    ESP_ERROR_CHECK(mcpwm_new_generator(oper, &gen_cfg, &slots_[index].generator));

    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(slots_[index].comparator, angleToPulse(90)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(
        slots_[index].generator,
        MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY,
                                     MCPWM_GEN_ACTION_HIGH)));
    ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(
        slots_[index].generator,
        MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, slots_[index].comparator,
                                       MCPWM_GEN_ACTION_LOW)));
    slots_[index].angle = 90;
    return ESP_OK;
}

esp_err_t ServoDriver::init()
{
    if (ready_) {
        return ESP_OK;
    }

    mcpwm_timer_config_t timer_cfg = {};
    timer_cfg.clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT;
    timer_cfg.resolution_hz = kTimebaseHz;
    timer_cfg.period_ticks = kPeriodUs;
    timer_cfg.count_mode = MCPWM_TIMER_COUNT_MODE_UP;

    // Group 0: up to 3 operators × 2 gens = 6 servos
    timer_cfg.group_id = 0;
    ESP_ERROR_CHECK(mcpwm_new_timer(&timer_cfg, &timer0_));
    for (size_t i = 0; i < 3; ++i) {
        ESP_ERROR_CHECK(setupOperator(0, i, timer0_));
    }

    // Group 1: 1 operator for the 7th servo
    timer_cfg.group_id = 1;
    ESP_ERROR_CHECK(mcpwm_new_timer(&timer_cfg, &timer1_));
    ESP_ERROR_CHECK(setupOperator(1, 3, timer1_));

    // Map servos 0..5 onto group0 ops (2 gens each), servo 6 onto group1
    // Operator capacity: each has 2 generators → ops 0,1,2 cover 6 servos
    const mcpwm_oper_handle_t map_oper[] = {
        operators_[0], operators_[0],
        operators_[1], operators_[1],
        operators_[2], operators_[2],
        operators_[3],
    };

    for (size_t i = 0; i < board::kServoCount; ++i) {
        ESP_ERROR_CHECK(attachServo(i, map_oper[i], board::kServoPins[i]));
    }

    ESP_ERROR_CHECK(mcpwm_timer_enable(timer0_));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer0_, MCPWM_TIMER_START_NO_STOP));
    ESP_ERROR_CHECK(mcpwm_timer_enable(timer1_));
    ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer1_, MCPWM_TIMER_START_NO_STOP));

    ready_ = true;
    ESP_LOGI(TAG, "%u servos ready (MCPWM 50 Hz, center 90°)",
             static_cast<unsigned>(board::kServoCount));
    return ESP_OK;
}

esp_err_t ServoDriver::setAngle(size_t index, int angle_deg)
{
    if (!ready_ || index >= board::kServoCount) {
        return ESP_ERR_INVALID_ARG;
    }
    angle_deg = std::clamp(angle_deg, kAngleMin, kAngleMax);
    ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(slots_[index].comparator,
                                                       angleToPulse(angle_deg)));
    slots_[index].angle = angle_deg;
    return ESP_OK;
}

int ServoDriver::getAngle(size_t index) const
{
    if (index >= board::kServoCount) {
        return 90;
    }
    return slots_[index].angle;
}

esp_err_t ServoDriver::centerAll()
{
    for (size_t i = 0; i < board::kServoCount; ++i) {
        ESP_ERROR_CHECK(setAngle(i, 90));
    }
    return ESP_OK;
}
