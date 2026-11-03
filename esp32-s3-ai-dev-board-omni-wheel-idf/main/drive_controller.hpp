#pragma once

#include "motor_driver.hpp"
#include "omni_kinematics.hpp"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <atomic>
#include <cstring>

// Applies twist commands with connection failsafe.
// If no fresh drive command arrives within kFailsafeMs, motors stop.
class DriveController
{
public:
    static DriveController &instance()
    {
        static DriveController inst;
        return inst;
    }

    void init()
    {
        MotorDriver::instance().init();
        mutex_ = xSemaphoreCreateMutex();
        configASSERT(mutex_ != nullptr);

        const esp_timer_create_args_t args = {
            .callback = &DriveController::onTimer,
            .arg = this,
            .dispatch_method = ESP_TIMER_TASK,
            .name = "drive_failsafe",
            .skip_unhandled_events = true,
        };
        ESP_ERROR_CHECK(esp_timer_create(&args, &timer_));
        ESP_ERROR_CHECK(esp_timer_start_periodic(timer_, 50 * 1000)); // 50 ms
        ESP_LOGI(TAG, "Drive controller ready (failsafe %d ms)", kFailsafeMs);
    }

    void setTwist(Twist twist)
    {
        twist = clampTwist(twist);
        WheelCommand cmd = inverseKinematics(twist);

        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(20)) == pdTRUE)
        {
            last_twist_ = twist;
            last_wheels_ = cmd;
            last_cmd_us_ = esp_timer_get_time();
            active_ = true;
            MotorDriver::instance().setWheels(cmd.speed);
            xSemaphoreGive(mutex_);
        }
    }

    void stop()
    {
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(50)) == pdTRUE)
        {
            last_twist_ = {};
            last_wheels_ = {};
            active_ = false;
            last_cmd_us_ = 0;
            MotorDriver::instance().stopAll();
            xSemaphoreGive(mutex_);
        }
    }

    Twist lastTwist() const
    {
        Twist t{};
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(20)) == pdTRUE)
        {
            t = last_twist_;
            xSemaphoreGive(mutex_);
        }
        return t;
    }

    bool isActive() const { return active_.load(); }

private:
    DriveController() = default;

    static constexpr const char *TAG = "Drive";
    static constexpr int kFailsafeMs = 350;

    SemaphoreHandle_t mutex_ = nullptr;
    esp_timer_handle_t timer_ = nullptr;
    Twist last_twist_{};
    WheelCommand last_wheels_{};
    int64_t last_cmd_us_ = 0;
    std::atomic<bool> active_{false};

    static void onTimer(void *arg)
    {
        static_cast<DriveController *>(arg)->failsafeTick();
    }

    void failsafeTick()
    {
        if (!active_.load())
        {
            return;
        }
        const int64_t now = esp_timer_get_time();
        if (xSemaphoreTake(mutex_, 0) != pdTRUE)
        {
            return;
        }
        if (active_ && last_cmd_us_ > 0 && (now - last_cmd_us_) > (kFailsafeMs * 1000))
        {
            active_ = false;
            last_twist_ = {};
            last_wheels_ = {};
            MotorDriver::instance().stopAll();
            ESP_LOGW(TAG, "Failsafe stop (command timeout)");
        }
        xSemaphoreGive(mutex_);
    }
};
