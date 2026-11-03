#ifndef USB_UVC_CAMERA_H
#define USB_UVC_CAMERA_H

#include "camera.h"

#include <cstdint>
#include <expected>
#include <string>

/**
 * USB UVC (MJPEG) camera for ESP32-S3 OTG Host (DM=GPIO19, DP=GPIO20).
 * Adapted from esp32-s3-ai-dev-board-test-idf for the Camera MCP API.
 */
class UsbUvcCamera : public Camera {
public:
    UsbUvcCamera();
    ~UsbUvcCamera() override;

    void SetExplainUrl(const std::string& url, const std::string& token) override;
    bool Capture() override;
    bool SetHMirror(bool enabled) override;
    bool SetVFlip(bool enabled) override;
    std::expected<std::string, std::string> Explain(const std::string& question) override;

    bool Connected() const;

private:
    bool StartHost();

    std::string explain_url_;
    std::string explain_token_;
    uint8_t* captured_data_ = nullptr;
    size_t captured_len_ = 0;
    bool started_ = false;
};

#endif  // USB_UVC_CAMERA_H
