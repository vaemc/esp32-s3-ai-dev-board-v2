#pragma once

#include "esp_err.h"
#include <cstddef>
#include <cstdint>

// USB UVC → latest JPEG buffer (ported from esp32-s3-usb-camera-stream)
class UsbCamera {
public:
    struct JpegView {
        const uint8_t *data = nullptr;
        size_t len = 0;
    };

    static UsbCamera &instance();

    esp_err_t start();
    // GPIO40 → MOS 管：true 拉高供电，false 拉低断电
    esp_err_t setPower(bool on);
    bool powered() const;
    bool connected() const;
    // Copies latest JPEG into caller buffer; returns copied length (0 if none).
    size_t copyLatestJpeg(uint8_t *dst, size_t dst_cap);
    // Allocates a copy (SPIRAM preferred); caller must free(). Returns nullptr if empty.
    uint8_t *takeLatestJpegCopy(size_t *out_len);

private:
    UsbCamera() = default;
    bool started_ = false;
    bool powered_ = false;
};
