#pragma once

#include "board_config.hpp"
#include <algorithm>
#include <cmath>

// 120° three-wheel omni inverse kinematics
// (same mapping as common ESP32 omni bots / makermoekoe-style layouts)
//
// Body frame: +Vx right, +Vy forward, +Omega CCW
// Wheel 0 at ~0°/rear-front axis, wheels 1/2 at ±120°

struct Twist
{
    float vx = 0.f;    // -1 .. 1  strafe
    float vy = 0.f;    // -1 .. 1  forward
    float omega = 0.f; // -1 .. 1  rotate
};

struct WheelCommand
{
    float speed[board::kWheelCount]{}; // -1 .. 1 signed
};

inline Twist clampTwist(Twist t)
{
    auto sat = [](float v) { return std::clamp(v, -1.f, 1.f); };
    return {sat(t.vx), sat(t.vy), sat(t.omega)};
}

inline WheelCommand inverseKinematics(Twist twist)
{
    twist = clampTwist(twist);

    constexpr float kSqrt3Over2 = 0.86602540378f;

    float w0 = twist.vy - twist.omega;
    float w1 = -0.5f * twist.vy - kSqrt3Over2 * twist.vx - twist.omega;
    float w2 = -0.5f * twist.vy + kSqrt3Over2 * twist.vx - twist.omega;

    const float peak = std::max({std::fabs(w0), std::fabs(w1), std::fabs(w2), 1.f});
    w0 /= peak;
    w1 /= peak;
    w2 /= peak;

    return WheelCommand{{w0, w1, w2}};
}
