#include "web_server.hpp"
#include "board_pins.hpp"
#include "mecanum_drive.hpp"
#include "servo_driver.hpp"
#include "usb_camera.hpp"
#include "web_ui.hpp"
#include "wifi_ap.hpp"

#include "cJSON.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr const char *TAG = "WebServer";
#define MJPEG_BOUNDARY "espcamboundary"

httpd_handle_t s_httpd = nullptr;

esp_err_t readBody(httpd_req_t *req, std::string &out)
{
    if (req->content_len <= 0 || req->content_len > 512) {
        return ESP_ERR_INVALID_SIZE;
    }
    out.resize(req->content_len);
    int received = 0;
    while (received < req->content_len) {
        int r = httpd_req_recv(req, out.data() + received, req->content_len - received);
        if (r <= 0) {
            return ESP_FAIL;
        }
        received += r;
    }
    return ESP_OK;
}

esp_err_t sendJson(httpd_req_t *req, cJSON *root)
{
    char *txt = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    if (!txt) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "json");
    }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    esp_err_t err = httpd_resp_send(req, txt, HTTPD_RESP_USE_STRLEN);
    free(txt);
    return err;
}

// Protocol: {"dp":"direction","value":"forward"|...}  {"dp":"servo","value":0-180}
bool applyCommandJson(const char *txt, size_t len)
{
    cJSON *json = cJSON_ParseWithLength(txt, len);
    if (!json) {
        return false;
    }
    const cJSON *dp = cJSON_GetObjectItem(json, "dp");
    const cJSON *value = cJSON_GetObjectItem(json, "value");
    bool ok = false;
    if (cJSON_IsString(dp) && dp->valuestring) {
        if (std::strcmp(dp->valuestring, "direction") == 0 && cJSON_IsString(value) &&
            value->valuestring) {
            ok = MecanumDrive::instance().applyDirectionName(value->valuestring);
            ESP_LOGI(TAG, "dir=%s ok=%d", value->valuestring, static_cast<int>(ok));
        } else if (std::strcmp(dp->valuestring, "servo") == 0 && cJSON_IsNumber(value)) {
            ok = ServoDriver::instance().setAngle(value->valueint) == ESP_OK;
            ESP_LOGI(TAG, "gimbal=%d ok=%d", value->valueint, static_cast<int>(ok));
        }
    }
    cJSON_Delete(json);
    return ok;
}

esp_err_t indexHandler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, kWebUiHtml, HTTPD_RESP_USE_STRLEN);
}

esp_err_t statusHandler(httpd_req_t *req)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "ssid", WifiAp::instance().ssid());
    cJSON_AddBoolToObject(root, "camera_powered", UsbCamera::instance().powered());
    cJSON_AddBoolToObject(root, "camera_connected", UsbCamera::instance().connected());
    cJSON_AddStringToObject(root, "direction", MecanumDrive::instance().currentName());
    cJSON_AddNumberToObject(root, "servo", ServoDriver::instance().getAngle());
    cJSON_AddNumberToObject(root, "servo_gpio", static_cast<int>(board::kServoPin));
    return sendJson(req, root);
}

esp_err_t cameraPowerHandler(httpd_req_t *req)
{
    std::string body;
    if (readBody(req, body) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "body");
    }
    cJSON *json = cJSON_Parse(body.c_str());
    if (!json) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "json");
    }
    const cJSON *on = cJSON_GetObjectItem(json, "on");
    bool enable = false;
    if (cJSON_IsBool(on)) {
        enable = cJSON_IsTrue(on);
    } else if (cJSON_IsNumber(on)) {
        enable = on->valueint != 0;
    } else {
        cJSON_Delete(json);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "fields");
    }
    cJSON_Delete(json);
    if (UsbCamera::instance().setPower(enable) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "power");
    }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

esp_err_t commandHandler(httpd_req_t *req)
{
    std::string body;
    if (readBody(req, body) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "body");
    }
    if (!applyCommandJson(body.c_str(), body.size())) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "command");
    }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

// MJPEG 必须异步：阻塞式 while 会占死整个 httpd，导致方向/云台指令进不来
void streamTask(void *arg)
{
    auto *req = static_cast<httpd_req_t *>(arg);
    esp_err_t res =
        httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=" MJPEG_BOUNDARY);
    if (res == ESP_OK) {
        httpd_resp_set_hdr(req, "Cache-Control", "no-store");
        httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    }

    char hdr[96];
    while (res == ESP_OK) {
        size_t len = 0;
        uint8_t *jpg = UsbCamera::instance().takeLatestJpegCopy(&len);
        if (!jpg) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        int n = std::snprintf(hdr, sizeof(hdr),
                              "\r\n--" MJPEG_BOUNDARY "\r\n"
                              "Content-Type: image/jpeg\r\n"
                              "Content-Length: %u\r\n\r\n",
                              static_cast<unsigned>(len));
        res = httpd_resp_send_chunk(req, hdr, n);
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, reinterpret_cast<const char *>(jpg), len);
        }
        free(jpg);
        if (res != ESP_OK) {
            break;
        }
        vTaskDelay(pdMS_TO_TICKS(30));
    }

    httpd_req_async_handler_complete(req);
    vTaskDelete(nullptr);
}

esp_err_t streamHandler(httpd_req_t *req)
{
    httpd_req_t *copy = nullptr;
    esp_err_t err = httpd_req_async_handler_begin(req, &copy);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "async begin failed: %s", esp_err_to_name(err));
        return err;
    }
    BaseType_t ok = xTaskCreate(streamTask, "mjpeg", 6144, copy, 5, nullptr);
    if (ok != pdPASS) {
        httpd_req_async_handler_complete(copy);
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

esp_err_t wsHandler(httpd_req_t *req)
{
    if (req->method == HTTP_GET) {
        ESP_LOGI(TAG, "WS handshake ok");
        return ESP_OK;
    }

    httpd_ws_frame_t frame = {};
    frame.type = HTTPD_WS_TYPE_TEXT;
    esp_err_t ret = httpd_ws_recv_frame(req, &frame, 0);
    if (ret != ESP_OK) {
        return ret;
    }
    if (frame.len == 0 || frame.len > 512) {
        return ESP_OK;
    }
    std::vector<uint8_t> buf(frame.len + 1);
    frame.payload = buf.data();
    ret = httpd_ws_recv_frame(req, &frame, frame.len);
    if (ret != ESP_OK) {
        return ret;
    }
    buf[frame.len] = 0;
    applyCommandJson(reinterpret_cast<const char *>(buf.data()), frame.len);
    return ESP_OK;
}

} // namespace

WebServer &WebServer::instance()
{
    static WebServer inst;
    return inst;
}

esp_err_t WebServer::start()
{
    if (started_) {
        return ESP_OK;
    }

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.server_port = 80;
    cfg.stack_size = 10 * 1024;
    cfg.max_open_sockets = 10;
    cfg.lru_purge_enable = true;
    cfg.max_uri_handlers = 12;
    cfg.uri_match_fn = httpd_uri_match_wildcard;
    ESP_ERROR_CHECK(httpd_start(&s_httpd, &cfg));

    httpd_uri_t routes[] = {
        {.uri = "/",
         .method = HTTP_GET,
         .handler = indexHandler,
         .user_ctx = nullptr,
         .is_websocket = false,
         .handle_ws_control_frames = false,
         .supported_subprotocol = nullptr},
        {.uri = "/api/status",
         .method = HTTP_GET,
         .handler = statusHandler,
         .user_ctx = nullptr,
         .is_websocket = false,
         .handle_ws_control_frames = false,
         .supported_subprotocol = nullptr},
        {.uri = "/api/command",
         .method = HTTP_POST,
         .handler = commandHandler,
         .user_ctx = nullptr,
         .is_websocket = false,
         .handle_ws_control_frames = false,
         .supported_subprotocol = nullptr},
        {.uri = "/api/camera",
         .method = HTTP_POST,
         .handler = cameraPowerHandler,
         .user_ctx = nullptr,
         .is_websocket = false,
         .handle_ws_control_frames = false,
         .supported_subprotocol = nullptr},
        {.uri = "/stream",
         .method = HTTP_GET,
         .handler = streamHandler,
         .user_ctx = nullptr,
         .is_websocket = false,
         .handle_ws_control_frames = false,
         .supported_subprotocol = nullptr},
        {.uri = "/ws",
         .method = HTTP_GET,
         .handler = wsHandler,
         .user_ctx = nullptr,
         .is_websocket = true,
         .handle_ws_control_frames = false,
         .supported_subprotocol = nullptr},
    };
    for (const auto &r : routes) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(s_httpd, &r));
    }

    started_ = true;
    ESP_LOGI(TAG, "HTTP+WS ready at http://192.168.4.1/  (async MJPEG)");
    return ESP_OK;
}
