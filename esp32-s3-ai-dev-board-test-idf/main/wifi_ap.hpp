#pragma once

#include "esp_err.h"

class WifiAp {
public:
    static WifiAp &instance();
    esp_err_t start();

private:
    WifiAp() = default;
    bool started_ = false;
};
