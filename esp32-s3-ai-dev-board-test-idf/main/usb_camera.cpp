#include "usb_camera.hpp"
#include "board_pins.hpp"

#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_private/usb_phy.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "hal/usb_serial_jtag_ll.h"
#include "sdkconfig.h"
#include "usb/usb_host.h"
#include "usb/usb_types_ch9.h"
#include "usb/uvc_host.h"

#include <cstdlib>
#include <cstring>

namespace {

constexpr const char *TAG = "UsbCamera";
constexpr int kUsbHostPrio = 15;
constexpr int kFrameQueueLen = 4;
constexpr int kEnumPowerCycleMs = 10;
constexpr int kEnumRetryIdleMs = 3000;
constexpr int kCamPwrSettleMs = 300;

void initCamPwrPin()
{
    static bool inited = false;
    if (inited) {
        return;
    }
    const gpio_config_t io = {
        .pin_bit_mask = 1ULL << static_cast<uint32_t>(board::kCamPwrPin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));
    gpio_set_level(board::kCamPwrPin, 0);
    inited = true;
    ESP_LOGI(TAG, "camera PWR GPIO%d default LOW (MOS off)", static_cast<int>(board::kCamPwrPin));
}

constexpr size_t kFrameBuf720p = 280 * 1024;
constexpr size_t kFrameBufSvga = 160 * 1024;
constexpr size_t kFrameBufVga = 100 * 1024;
constexpr size_t kFrameBufQvga = 40 * 1024;

struct JpegSlot {
    uint8_t *data = nullptr;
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

size_t frameBufForRes(uint16_t h, uint16_t v)
{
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

void publishJpeg(const uint8_t *data, size_t len)
{
    uint8_t *copy = static_cast<uint8_t *>(
        heap_caps_malloc(len, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!copy) {
        copy = static_cast<uint8_t *>(malloc(len));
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
/** Must return true or USB host cancels enumeration (seen as "Canceled enumeration"). */
bool usbEnumFilterCb(const usb_device_desc_t *dev_desc, uint8_t *bConfigurationValue)
{
    *bConfigurationValue = 1;
    ESP_LOGI(TAG, "enum OK VID=0x%04X PID=0x%04X bcdUSB=0x%04X class=0x%02X",
             dev_desc->idVendor, dev_desc->idProduct, dev_desc->bcdUSB, dev_desc->bDeviceClass);
    return true;
}
#endif

void usbOtgPhyInit()
{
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

void usbRootPortPowerCycle()
{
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

void usbLibTask(void * /*arg*/)
{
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
            // Do not power-cycle while stream_open() is waiting — it cancels enumeration.
            if (!s_cam_connected && !s_uvc_device_seen && !s_stream_opening &&
                (xTaskGetTickCount() - last_cycle) >= pdMS_TO_TICKS(kEnumRetryIdleMs)) {
                usbRootPortPowerCycle();
                last_cycle = xTaskGetTickCount();
            }
        }
    }
}

bool frameCb(const uvc_host_frame_t *frame, void *user_ctx)
{
    auto *q = *static_cast<QueueHandle_t *>(user_ctx);
    if (xQueueSendToBack(q, &frame, 0) != pdPASS) {
        ESP_LOGW(TAG, "frame queue full, drop");
        return true;
    }
    return false;
}

void streamCb(const uvc_host_stream_event_data_t *event, void * /*user_ctx*/)
{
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

void uvcDriverEventCb(const uvc_host_driver_event_data_t *event, void * /*user_ctx*/)
{
    if (event->type == UVC_HOST_DRIVER_EVENT_DEVICE_CONNECTED) {
        s_uvc_device_seen = true;
        ESP_LOGI(TAG, "UVC connected addr=%d formats=%u", event->device_connected.dev_addr,
                 static_cast<unsigned>(event->device_connected.frame_info_num));

        size_t n = event->device_connected.frame_info_num;
        uvc_host_frame_info_t *list =
            static_cast<uvc_host_frame_info_t *>(calloc(n, sizeof(uvc_host_frame_info_t)));
        if (list) {
            size_t got = n;
            if (uvc_host_get_frame_list(event->device_connected.dev_addr,
                                        event->device_connected.uvc_stream_index,
                                        reinterpret_cast<uvc_host_frame_info_t(*)[]>(list),
                                        &got) == ESP_OK) {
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

void uvcStreamTask(void * /*arg*/)
{
    static const struct {
        uint16_t h, v;
        float fps;
        size_t urb_size;
    } tries[] = {
        {320, 240, 30.0f, 8 * 1024},  {640, 480, 15.0f, 12 * 1024},
        {640, 480, 30.0f, 12 * 1024}, {800, 600, 10.0f, 16 * 1024},
        {1280, 720, 5.0f, 20 * 1024}, {1280, 720, 30.0f, 20 * 1024},
    };

    while (true) {
        uvc_host_stream_hdl_t stream = nullptr;
        esp_err_t err = ESP_FAIL;

        for (size_t i = 0; i < sizeof(tries) / sizeof(tries[0]); ++i) {
            const size_t frame_size = frameBufForRes(tries[i].h, tries[i].v);
            uvc_host_stream_config_t cfg = {};
            cfg.event_cb = streamCb;
            cfg.frame_cb = frameCb;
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
            cfg.advanced.number_of_urbs = 4;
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
        ESP_LOGI(TAG, "streaming → http://192.168.4.1/stream");

        while (s_cam_connected) {
            uvc_host_frame_t *frame = nullptr;
            if (xQueueReceive(s_frame_q, &frame, pdMS_TO_TICKS(3000)) == pdPASS) {
                publishJpeg(frame->data, frame->data_len);
                uvc_host_frame_return(stream, frame);
            } else {
                ESP_LOGW(TAG, "frame timeout");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

} // namespace

UsbCamera &UsbCamera::instance()
{
    static UsbCamera inst;
    return inst;
}

bool UsbCamera::connected() const
{
    return s_cam_connected;
}

bool UsbCamera::powered() const
{
    return powered_;
}

esp_err_t UsbCamera::setPower(bool on)
{
    initCamPwrPin();
    gpio_set_level(board::kCamPwrPin, on ? 1 : 0);
    powered_ = on;
    ESP_LOGI(TAG, "camera PWR GPIO%d %s", static_cast<int>(board::kCamPwrPin),
             on ? "HIGH (MOS on)" : "LOW (MOS off)");
    if (on) {
        vTaskDelay(pdMS_TO_TICKS(kCamPwrSettleMs));
    }
    return ESP_OK;
}

size_t UsbCamera::copyLatestJpeg(uint8_t *dst, size_t dst_cap)
{
    if (!dst || !dst_cap) {
        return 0;
    }
    size_t n = 0;
    xSemaphoreTake(s_latest_lock, portMAX_DELAY);
    if (s_latest.data && s_latest.len && s_latest.len <= dst_cap) {
        std::memcpy(dst, s_latest.data, s_latest.len);
        n = s_latest.len;
    }
    xSemaphoreGive(s_latest_lock);
    return n;
}

uint8_t *UsbCamera::takeLatestJpegCopy(size_t *out_len)
{
    if (out_len) {
        *out_len = 0;
    }
    uint8_t *jpg = nullptr;
    size_t len = 0;
    xSemaphoreTake(s_latest_lock, portMAX_DELAY);
    if (s_latest.data && s_latest.len) {
        jpg = static_cast<uint8_t *>(malloc(s_latest.len));
        if (jpg) {
            std::memcpy(jpg, s_latest.data, s_latest.len);
            len = s_latest.len;
        }
    }
    xSemaphoreGive(s_latest_lock);
    if (out_len) {
        *out_len = len;
    }
    return jpg;
}

esp_err_t UsbCamera::start()
{
    if (started_) {
        return ESP_OK;
    }

    s_frame_q = xQueueCreate(kFrameQueueLen, sizeof(uvc_host_frame_t *));
    s_latest_lock = xSemaphoreCreateMutex();
    if (!s_frame_q || !s_latest_lock) {
        return ESP_ERR_NO_MEM;
    }

    initCamPwrPin();

    esp_log_level_set("ENUM", ESP_LOG_DEBUG);
    esp_log_level_set("HUB", ESP_LOG_INFO);
    esp_log_level_set("USBH", ESP_LOG_INFO);

    usbOtgPhyInit();

    usb_host_config_t host_config = {};
    host_config.skip_phy_setup = true;
    host_config.intr_flags = ESP_INTR_FLAG_LEVEL1;
#if CONFIG_USB_HOST_ENABLE_ENUM_FILTER_CALLBACK
    host_config.enum_filter_cb = usbEnumFilterCb;
#endif
    ESP_ERROR_CHECK(usb_host_install(&host_config));

    assert(xTaskCreatePinnedToCore(usbLibTask, "usb_lib", 4096, nullptr, kUsbHostPrio, nullptr,
                                   0) == pdTRUE);

    const uvc_host_driver_config_t uvc_cfg = {
        .driver_task_stack_size = 6 * 1024,
        .driver_task_priority = kUsbHostPrio + 1,
        .xCoreID = 0,
        .create_background_task = true,
        .event_cb = uvcDriverEventCb,
        .user_ctx = nullptr,
    };
    ESP_ERROR_CHECK(uvc_host_install(&uvc_cfg));

    vTaskDelay(pdMS_TO_TICKS(100));
    usbRootPortPowerCycle();

    assert(xTaskCreatePinnedToCore(uvcStreamTask, "uvc_stream", 8 * 1024, nullptr,
                                   kUsbHostPrio - 1, nullptr, 1) == pdTRUE);

    started_ = true;
    ESP_LOGI(TAG, "USB camera stack started");
    return ESP_OK;
}
