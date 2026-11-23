#pragma once

#include "esp_err.h"

class WebServer {
public:
    static WebServer &instance();
    esp_err_t start();

private:
    WebServer() = default;
    bool started_ = false;
};
