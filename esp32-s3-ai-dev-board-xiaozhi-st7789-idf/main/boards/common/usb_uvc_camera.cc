#include "usb_uvc_camera.h"

#include "board.h"
#include "system_info.h"

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_private/usb_phy.h>
#include <hal/usb_serial_jtag_ll.h>
#include <sdkconfig.h>
#include <usb/usb_host.h>
#include <usb/usb_types_ch9.h>
#include <usb/uvc_host.h>

#include <cstdlib>
#include <cstring>

#define TAG "UsbUvcCamera"

namespace {

constexpr int kUsbHostPrio = 15;
constexpr int kFrameQueueLen = 4;
constexpr int kEnumPowerCycleMs = 10;
constexpr int kEnumRetryIdleMs = 3000;

constexpr size_t kFrameBuf720p = 280 * 1024;
constexpr size_t kFrameBufSvga = 160 * 1024;
constexpr size_t kFrameBufVga = 100 * 1024;
constexpr size_t kFrameBufQvga = 40 * 1024;

struct JpegSlot {
    uint8_t* data = nullptr;
    size_t len = 0;
};

usb_phy_handle_t s_phy = nullptr;
QueueHandle_t s_frame_q = nullptr;
SemaphoreHandle_t s_latest_lock = nullptr;
JpegSlot s_latest{};
volatile bool s_cam_connected = false;
volatile bool s_uvc_device_seen = false;
volatile bool s_stream_opening = false;
int s_power_cycles = 0;

size_t FrameBufForRes(uint16_t h, uint16_t v) {
    const uint32_t pixels = static_cast<uint32_t>(h) * v;
    if (pixels >= 1280 * 720) {
        return kFrameBuf720p;
    }
    if (pixels >= 800 * 600) {
        return kFrameBufSvga;
    }
    if (pixels >= 640 * 480) {
        return kFrameBufVga;
    }
    return kFrameBufQvga;
}

void PublishJpeg(const uint8_t* data, size_t len) {
    uint8_t* copy =
        static_cast<uint8_t*>(heap_caps_malloc(len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!copy) {
        copy = static_cast<uint8_t*>(malloc(len));
    }
    if (!copy) {
        return;
    }
    std::memcpy(copy, data, len);

    xSemaphoreTake(s_latest_lock, portMAX_DELAY);
    free(s_latest.data);
    s_latest.data = copy;
    s_latest.len = len;
    xSemaphoreGive(s_latest_lock);
}

#if CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
bool UsbEnumFilterCb(const usb_device_desc_t* dev_desc, uint8_t* bConfigurationValue) {
    *bConfigurationValue = 1;
    ESP_LOGI(TAG, "enum OK VID=0x%04X PID=0x%04X bcdUSB=0x%04X class=0x%02X", dev_desc->idVendor,
             dev_desc->idProduct, dev_desc->bcdUSB, dev_desc->bDeviceClass);
    return true;
}
#endif

void UsbOtgPhyInit() {
    ESP_LOGI(TAG, "USB-Serial-JTAG pad off → OTG Host (DM=GPIO19 / DP=GPIO20)");
    usb_serial_jtag_ll_phy_enable_pad(false);

    const usb_phy_config_t phy_config = {
        .controller = USB_PHY_CTRL_OTG,
        .target = USB_PHY_TARGET_INT,
        .otg_mode = USB_OTG_MODE_HOST,
        .otg_speed = USB_PHY_SPEED_UNDEFINED,
        .ext_io_conf = nullptr,
        .otg_io_conf = nullptr,
    };
    ESP_ERROR_CHECK(usb_new_phy(&phy_config, &s_phy));
}

void UsbRootPortPowerCycle() {
    ESP_LOGW(TAG, "Root port power-cycle #%d", s_power_cycles + 1);
    esp_err_t err = usb_host_lib_set_root_port_power(false);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "power(false): %s", esp_err_to_name(err));
    }
    vTaskDelay(pdMS_TO_TICKS(kEnumPowerCycleMs));
    err = usb_host_lib_set_root_port_power(true);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "power(true): %s", esp_err_to_name(err));
    }
    s_power_cycles++;
    vTaskDelay(pdMS_TO_TICKS(200));
}

void UsbLibTask(void* /*arg*/) {
    TickType_t last_cycle = xTaskGetTickCount();
    while (true) {
        uint32_t flags = 0;
        esp_err_t err = usb_host_lib_handle_events(pdMS_TO_TICKS(kEnumRetryIdleMs), &flags);
        if (err == ESP_OK) {
            if (flags & USB_HOST_LIB_EVENT_FLAGS_NO_CLIENTS) {
                usb_host_device_free_all();
            }
            if (flags & USB_HOST_LIB_EVENT_FLAGS_ALL_FREE) {
                ESP_LOGI(TAG, "USB: all devices freed");
                s_uvc_device_seen = false;
            }
        } else if (err == ESP_ERR_TIMEOUT) {
            if (!s_cam_connected && !s_uvc_device_seen && !s_stream_opening &&
                (xTaskGetTickCount() - last_cycle) >= pdMS_TO_TICKS(kEnumRetryIdleMs)) {
                UsbRootPortPowerCycle();
                last_cycle = xTaskGetTickCount();
            }
        }
    }
}

bool FrameCb(const uvc_host_frame_t* frame, void* user_ctx) {
    auto* q = *static_cast<QueueHandle_t*>(user_ctx);
    if (xQueueSendToBack(q, &frame, 0) != pdPASS) {
        ESP_LOGW(TAG, "frame queue full, drop");
        return true;
    }
    return false;
}

void StreamCb(const uvc_host_stream_event_data_t* event, void* /*user_ctx*/) {
    switch (event->type) {
        case UVC_HOST_TRANSFER_ERROR:
            ESP_LOGE(TAG, "USB transfer error: %d", event->transfer_error.error);
            break;
        case UVC_HOST_DEVICE_DISCONNECTED:
            ESP_LOGW(TAG, "camera unplugged");
            s_cam_connected = false;
            s_uvc_device_seen = false;
            uvc_host_stream_close(event->device_disconnected.stream_hdl);
            break;
        case UVC_HOST_FRAME_BUFFER_OVERFLOW:
            ESP_LOGW(TAG, "frame buffer overflow");
            break;
        case UVC_HOST_FRAME_BUFFER_UNDERFLOW:
            ESP_LOGW(TAG, "frame buffer underflow");
            break;
        default:
            break;
    }
}

void UvcDriverEventCb(const uvc_host_driver_event_data_t* event, void* /*user_ctx*/) {
    if (event->type == UVC_HOST_DRIVER_EVENT_DEVICE_CONNECTED) {
        s_uvc_device_seen = true;
        ESP_LOGI(TAG, "UVC connected addr=%d formats=%u", event->device_connected.dev_addr,
                 static_cast<unsigned>(event->device_connected.frame_info_num));

        size_t n = event->device_connected.frame_info_num;
        auto* list = static_cast<uvc_host_frame_info_t*>(calloc(n, sizeof(uvc_host_frame_info_t)));
        if (list) {
            size_t got = n;
            if (uvc_host_get_frame_list(
                    event->device_connected.dev_addr, event->device_connected.uvc_stream_index,
                    reinterpret_cast<uvc_host_frame_info_t(*)[]>(list), &got) == ESP_OK) {
                for (size_t i = 0; i < got; ++i) {
                    ESP_LOGI(TAG, "  format[%u]: %dx%d fmt=%d interval=%lu",
                             static_cast<unsigned>(i), list[i].h_res, list[i].v_res,
                             static_cast<int>(list[i].format),
                             static_cast<unsigned long>(list[i].default_interval));
                }
            }
            free(list);
        }
    }
}

void UvcStreamTask(void* /*arg*/) {
    static const struct {
        uint16_t h, v;
        float fps;
        size_t urb_size;
    } tries[] = {
        // This board's UVC camera advertises 640x480 / 480x320 / 800x480 / 1280x720.
        // 320x240 is not in the descriptor and only burns the open timeout.
        {640, 480, 15.0f, 8 * 1024},  {640, 480, 25.0f, 8 * 1024},   {480, 320, 15.0f, 8 * 1024},
        {800, 480, 15.0f, 12 * 1024}, {1280, 720, 10.0f, 12 * 1024},
    };

    while (true) {
        uvc_host_stream_hdl_t stream = nullptr;
        esp_err_t err = ESP_FAIL;

        for (size_t i = 0; i < sizeof(tries) / sizeof(tries[0]); ++i) {
            const size_t frame_size = FrameBufForRes(tries[i].h, tries[i].v);
            uvc_host_stream_config_t cfg = {};
            cfg.event_cb = StreamCb;
            cfg.frame_cb = FrameCb;
            cfg.user_ctx = &s_frame_q;
            cfg.usb.vid = UVC_HOST_ANY_VID;
            cfg.usb.pid = UVC_HOST_ANY_PID;
            cfg.usb.uvc_stream_index = 0;
            cfg.vs_format.h_res = tries[i].h;
            cfg.vs_format.v_res = tries[i].v;
            cfg.vs_format.fps = tries[i].fps;
            cfg.vs_format.format = UVC_VS_FORMAT_MJPEG;
            cfg.advanced.number_of_frame_buffers = kFrameQueueLen;
            cfg.advanced.frame_size = frame_size;
            // Two small URBs: four 12KB DMA buffers exhausted internal RAM and
            // made the boot-time TLS cert check return PSA_ERROR_INSUFFICIENT_MEMORY.
            cfg.advanced.number_of_urbs = 2;
            cfg.advanced.urb_size = tries[i].urb_size;
            cfg.advanced.frame_heap_caps = MALLOC_CAP_SPIRAM;

            ESP_LOGI(TAG, "try UVC %ux%u@%.0f MJPEG …", tries[i].h, tries[i].v, tries[i].fps);
            s_stream_opening = true;
            err = uvc_host_stream_open(&cfg, pdMS_TO_TICKS(8000), &stream);
            s_stream_opening = false;
            if (err == ESP_OK) {
                ESP_LOGI(TAG, "UVC open OK: %ux%u@%.0f", tries[i].h, tries[i].v, tries[i].fps);
                break;
            }
            ESP_LOGW(TAG, "open failed (%s)", esp_err_to_name(err));
            stream = nullptr;
            vTaskDelay(pdMS_TO_TICKS(200));
        }

        if (err != ESP_OK || !stream) {
            vTaskDelay(pdMS_TO_TICKS(5000));
            continue;
        }

        s_cam_connected = true;
        ESP_ERROR_CHECK(uvc_host_stream_start(stream));
        ESP_LOGI(TAG, "USB UVC streaming");

        while (s_cam_connected) {
            uvc_host_frame_t* frame = nullptr;
            if (xQueueReceive(s_frame_q, &frame, pdMS_TO_TICKS(3000)) == pdPASS) {
                PublishJpeg(frame->data, frame->data_len);
                uvc_host_frame_return(stream, frame);
            } else {
                ESP_LOGW(TAG, "frame timeout");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

}  // namespace

UsbUvcCamera::UsbUvcCamera() {
    // USB host and the UVC stream start on the first Capture(). Opening them
    // here reserves internal DMA RAM before Wi-Fi TLS and the version check fails.
}

UsbUvcCamera::~UsbUvcCamera() {
    free(captured_data_);
    captured_data_ = nullptr;
    captured_len_ = 0;
}

bool UsbUvcCamera::Connected() const { return s_cam_connected; }

bool UsbUvcCamera::StartHost() {
    if (started_) {
        return true;
    }

    s_frame_q = xQueueCreate(kFrameQueueLen, sizeof(uvc_host_frame_t*));
    s_latest_lock = xSemaphoreCreateMutex();
    if (!s_frame_q || !s_latest_lock) {
        return false;
    }

    esp_log_level_set("ENUM", ESP_LOG_DEBUG);
    esp_log_level_set("HUB", ESP_LOG_INFO);
    esp_log_level_set("USBH", ESP_LOG_INFO);

    UsbOtgPhyInit();

    usb_host_config_t host_config = {};
    host_config.skip_phy_setup = true;
    host_config.intr_flags = ESP_INTR_FLAG_LEVEL1;
#if CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
    host_config.enum_filter_cb = UsbEnumFilterCb;
#endif
    ESP_ERROR_CHECK(usb_host_install(&host_config));

    assert(xTaskCreatePinnedToCore(UsbLibTask, "usb_lib", 4096, nullptr, kUsbHostPrio, nullptr,
                                   0) == pdTRUE);

    const uvc_host_driver_config_t uvc_cfg = {
        .driver_task_stack_size = 6 * 1024,
        .driver_task_priority = kUsbHostPrio + 1,
        .xCoreID = 0,
        .create_background_task = true,
        .event_cb = UvcDriverEventCb,
        .user_ctx = nullptr,
    };
    ESP_ERROR_CHECK(uvc_host_install(&uvc_cfg));

    vTaskDelay(pdMS_TO_TICKS(100));
    UsbRootPortPowerCycle();

    // Keep the stream task off CPU1 so it does not share that core with LVGL.
    assert(xTaskCreatePinnedToCore(UvcStreamTask, "uvc_stream", 8 * 1024, nullptr, kUsbHostPrio - 1,
                                   nullptr, 0) == pdTRUE);

    started_ = true;
    ESP_LOGI(TAG, "USB camera stack started");
    return true;
}

void UsbUvcCamera::SetExplainUrl(const std::string& url, const std::string& token) {
    explain_url_ = url;
    explain_token_ = token;
}

bool UsbUvcCamera::Capture() {
    if (!StartHost()) {
        ESP_LOGE(TAG, "Capture failed: USB host did not start");
        return false;
    }

    // First open enumerates the camera and negotiates a format; allow that to finish.
    for (int i = 0; i < 200; ++i) {
        xSemaphoreTake(s_latest_lock, portMAX_DELAY);
        const bool ready = s_latest.data != nullptr && s_latest.len > 0;
        xSemaphoreGive(s_latest_lock);
        if (ready) {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }

    xSemaphoreTake(s_latest_lock, portMAX_DELAY);
    if (!s_latest.data || s_latest.len == 0) {
        xSemaphoreGive(s_latest_lock);
        ESP_LOGE(TAG, "Capture failed: no JPEG frame available");
        return false;
    }

    free(captured_data_);
    captured_data_ =
        static_cast<uint8_t*>(heap_caps_malloc(s_latest.len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!captured_data_) {
        captured_data_ = static_cast<uint8_t*>(malloc(s_latest.len));
    }
    if (!captured_data_) {
        xSemaphoreGive(s_latest_lock);
        ESP_LOGE(TAG, "Capture failed: out of memory (%u bytes)", (unsigned)s_latest.len);
        return false;
    }
    std::memcpy(captured_data_, s_latest.data, s_latest.len);
    captured_len_ = s_latest.len;
    xSemaphoreGive(s_latest_lock);

    ESP_LOGI(TAG, "Captured JPEG frame: %u bytes", (unsigned)captured_len_);
    return true;
}

bool UsbUvcCamera::SetHMirror(bool /*enabled*/) { return false; }

bool UsbUvcCamera::SetVFlip(bool /*enabled*/) { return false; }

std::expected<std::string, std::string> UsbUvcCamera::Explain(const std::string& question) {
    if (explain_url_.empty()) {
        return std::unexpected("Image explain URL or token is not set");
    }
    if (!captured_data_ || captured_len_ == 0) {
        return std::unexpected("No camera frame captured");
    }

    auto network = Board::GetInstance().GetNetwork();
    auto http = network->CreateHttp(3);
    std::string boundary = "----ESP32_CAMERA_BOUNDARY";

    http->SetHeader("Device-Id", SystemInfo::GetMacAddress().c_str());
    http->SetHeader("Client-Id", Board::GetInstance().GetUuid().c_str());
    if (!explain_token_.empty()) {
        http->SetHeader("Authorization", "Bearer " + explain_token_);
    }
    http->SetHeader("Content-Type", "multipart/form-data; boundary=" + boundary);
    http->SetHeader("Transfer-Encoding", "chunked");
    if (auto opened = http->Open("POST", explain_url_); !opened) {
        ESP_LOGE(TAG, "Failed to connect to explain URL: %s", opened.error().ToString().c_str());
        return std::unexpected("Failed to connect to explain URL");
    }

    {
        std::string question_field;
        question_field += "--" + boundary + "\r\n";
        question_field += "Content-Disposition: form-data; name=\"question\"\r\n";
        question_field += "\r\n";
        question_field += question + "\r\n";
        http->Write(question_field.c_str(), question_field.size());
    }
    {
        std::string file_header;
        file_header += "--" + boundary + "\r\n";
        file_header += "Content-Disposition: form-data; name=\"file\"; filename=\"camera.jpg\"\r\n";
        file_header += "Content-Type: image/jpeg\r\n";
        file_header += "\r\n";
        http->Write(file_header.c_str(), file_header.size());
    }

    const size_t total_sent = captured_len_;
    http->Write(reinterpret_cast<const char*>(captured_data_), captured_len_);

    {
        std::string multipart_footer;
        multipart_footer += "\r\n--" + boundary + "--\r\n";
        http->Write(multipart_footer.c_str(), multipart_footer.size());
    }
    http->Write("", 0);

    auto status_code = http->GetStatusCode();
    if (!status_code) {
        ESP_LOGE(TAG, "Failed to read HTTP status: %s", status_code.error().ToString().c_str());
        http->Close();
        return std::unexpected("Failed to upload photo");
    }
    if (*status_code != 200) {
        ESP_LOGE(TAG, "Failed to upload photo, status code: %d", *status_code);
        http->Close();
        return std::unexpected("Failed to upload photo");
    }

    std::string result = http->ReadAll();
    http->Close();

    ESP_LOGI(TAG, "Explain image size=%d bytes, question=%s\n%s", (int)total_sent, question.c_str(),
             result.c_str());
    return result;
}
