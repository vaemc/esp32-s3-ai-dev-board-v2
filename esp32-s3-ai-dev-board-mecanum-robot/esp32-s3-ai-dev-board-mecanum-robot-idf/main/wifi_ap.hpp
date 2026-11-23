#pragma once

#include "esp_err.h"

class WifiAp {
public:
    static WifiAp &instance();
    esp_err_t start();
    const char *ssid() const { return ssid_; }

private:
    WifiAp() = default;
    bool started_ = false;
    char ssid_[33] = {};
};
