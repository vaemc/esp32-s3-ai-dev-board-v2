#ifndef MOTION_CONTROLLER_H
#define MOTION_CONTROLLER_H

#include "config.h"
#include "mcp_server.h"

#include <driver/gpio.h>
#include <driver/mcpwm_prelude.h>
#include <esp_log.h>

#include <string>

// Local MCP for motor 1 (GPIO13/14) and the GPIO38 servo.
class MotionController {
private:
    static constexpr const char* TAG = "Motion";
    static constexpr uint32_t kTimebaseHz = 1000000;
    static constexpr uint32_t kPeriodUs = 20000;
    static constexpr uint32_t kPulseMinUs = 500;
    static constexpr uint32_t kPulseMaxUs = 2500;
    static constexpr int kAngleMin = 0;
    static constexpr int kAngleMax = 180;

    mcpwm_timer_handle_t timer_ = nullptr;
    mcpwm_oper_handle_t oper_ = nullptr;
    mcpwm_cmpr_handle_t comparator_ = nullptr;
    mcpwm_gen_handle_t generator_ = nullptr;
    int angle_ = SERVO_CENTER_ANGLE;

    static int ClampAngle(int angle) {
        if (angle < kAngleMin) {
            return kAngleMin;
        }
        if (angle > kAngleMax) {
            return kAngleMax;
        }
        return angle;
    }

    static uint32_t AngleToPulseUs(int angle) {
        angle = ClampAngle(angle);
        return kPulseMinUs + static_cast<uint32_t>(angle - kAngleMin) *
                                 (kPulseMaxUs - kPulseMinUs) / (kAngleMax - kAngleMin);
    }

    void SetMotor(int in1, int in2, const char* state) {
        gpio_set_level(MOTOR1_IN1_GPIO, in1);
        gpio_set_level(MOTOR1_IN2_GPIO, in2);
        ESP_LOGI(TAG, "motor1 %s IN1=%d IN2=%d", state, in1, in2);
    }

    void SetServoAngle(int angle) {
        angle = ClampAngle(angle);
        ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_, AngleToPulseUs(angle)));
        angle_ = angle;
        ESP_LOGI(TAG, "servo GPIO%d -> %d deg", SERVO_GPIO, angle_);
    }

    void InitMotor() {
        gpio_config_t io_conf = {};
        io_conf.pin_bit_mask = (1ULL << MOTOR1_IN1_GPIO) | (1ULL << MOTOR1_IN2_GPIO);
        io_conf.mode = GPIO_MODE_OUTPUT;
        io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
        io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io_conf.intr_type = GPIO_INTR_DISABLE;
        ESP_ERROR_CHECK(gpio_config(&io_conf));
        SetMotor(0, 0, "stop");
    }

    void InitServo() {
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
        gen_cfg.gen_gpio_num = SERVO_GPIO;
        ESP_ERROR_CHECK(mcpwm_new_generator(oper_, &gen_cfg, &generator_));
        ESP_ERROR_CHECK(mcpwm_comparator_set_compare_value(comparator_, AngleToPulseUs(angle_)));
        ESP_ERROR_CHECK(mcpwm_generator_set_action_on_timer_event(
            generator_,
            MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY,
                                         MCPWM_GEN_ACTION_HIGH)));
        ESP_ERROR_CHECK(mcpwm_generator_set_action_on_compare_event(
            generator_, MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, comparator_,
                                                       MCPWM_GEN_ACTION_LOW)));
        ESP_ERROR_CHECK(mcpwm_timer_enable(timer_));
        ESP_ERROR_CHECK(mcpwm_timer_start_stop(timer_, MCPWM_TIMER_START_NO_STOP));
        ESP_LOGI(TAG, "servo GPIO%d ready at %d deg", SERVO_GPIO, angle_);
    }

    void RegisterTools() {
        auto& mcp = McpServer::GetInstance();
        mcp.AddTool("self.motor.forward",
                    "第1路电机正转（全速）。用户说「电机正转」或「正转」时调用。"
                    "GPIO13 输出高电平，GPIO14 输出低电平。只控制第1路电机。",
                    PropertyList(), [this](const PropertyList&) -> ReturnValue {
                        SetMotor(1, 0, "forward");
                        return std::string("电机已正转");
                    });
        mcp.AddTool("self.motor.reverse",
                    "第1路电机反转（全速）。用户说「电机反转」或「反转」时调用。"
                    "GPIO13 输出低电平，GPIO14 输出高电平。只控制第1路电机。",
                    PropertyList(), [this](const PropertyList&) -> ReturnValue {
                        SetMotor(0, 1, "reverse");
                        return std::string("电机已反转");
                    });
        mcp.AddTool("self.motor.stop",
                    "第1路电机停止转动。用户说「电机停止」「电机停止转动」或「电机停下」时调用。"
                    "GPIO13 和 GPIO14 都输出低电平。",
                    PropertyList(), [this](const PropertyList&) -> ReturnValue {
                        SetMotor(0, 0, "stop");
                        return std::string("电机已停止");
                    });
        mcp.AddTool("self.servo.set_angle",
                    "把 GPIO38 舵机转到指定角度。用户说「舵机转动到80度」时 angle=80，"
                    "说「转到110度」时 angle=110。角度范围 0 到 180。",
                    PropertyList({Property("angle", kPropertyTypeInteger, kAngleMin, kAngleMax)}),
                    [this](const PropertyList& properties) -> ReturnValue {
                        int angle = properties["angle"].value<int>();
                        SetServoAngle(angle);
                        return "舵机已转到" + std::to_string(angle_) + "度";
                    });
        mcp.AddTool("self.servo.center",
                    "舵机回中。用户说「舵机回中」或「舵机回正」时调用，把 GPIO38 舵机转到 90 度。",
                    PropertyList(), [this](const PropertyList&) -> ReturnValue {
                        SetServoAngle(SERVO_CENTER_ANGLE);
                        return std::string("舵机已回中，当前90度");
                    });
    }

public:
    MotionController() {
        InitMotor();
        InitServo();
        RegisterTools();
    }
};

#endif  // MOTION_CONTROLLER_H
