#include "web_server.hpp"
#include "audio_loopback.hpp"
#include "led_driver.hpp"
#include "motor_driver.hpp"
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

MotorDriver::Dir parseDir(const char *s)
{
    if (!s) {
        return MotorDriver::Dir::Stop;
    }
    if (std::strcmp(s, "fwd") == 0 || std::strcmp(s, "forward") == 0) {
        return MotorDriver::Dir::Forward;
    }
    if (std::strcmp(s, "rev") == 0 || std::strcmp(s, "reverse") == 0) {
        return MotorDriver::Dir::Reverse;
    }
    return MotorDriver::Dir::Stop;
}

const char *dirToStr(MotorDriver::Dir d)
{
    switch (d) {
    case MotorDriver::Dir::Forward:
        return "fwd";
    case MotorDriver::Dir::Reverse:
        return "rev";
    default:
        return "stop";
    }
}

LedDriver::Mode parseLedMode(const char *s)
{
    if (!s) {
        return LedDriver::Mode::Off;
    }
    if (std::strcmp(s, "static") == 0) {
        return LedDriver::Mode::Static;
    }
    if (std::strcmp(s, "breathing") == 0) {
        return LedDriver::Mode::Breathing;
    }
    if (std::strcmp(s, "rainbow") == 0) {
        return LedDriver::Mode::Rainbow;
    }
    if (std::strcmp(s, "blink") == 0) {
        return LedDriver::Mode::Blink;
    }
    if (std::strcmp(s, "fade") == 0) {
        return LedDriver::Mode::Fade;
    }
    if (std::strcmp(s, "random") == 0) {
        return LedDriver::Mode::Random;
    }
    return LedDriver::Mode::Off;
}

const char *ledModeToStr(LedDriver::Mode m)
{
    switch (m) {
    case LedDriver::Mode::Static:
        return "static";
    case LedDriver::Mode::Breathing:
        return "breathing";
    case LedDriver::Mode::Rainbow:
        return "rainbow";
    case LedDriver::Mode::Blink:
        return "blink";
    case LedDriver::Mode::Fade:
        return "fade";
    case LedDriver::Mode::Random:
        return "random";
    default:
        return "off";
    }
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

    cJSON *motors = cJSON_AddArrayToObject(root, "motors");
    for (size_t i = 0; i < board::kMotorCount; ++i) {
        auto st = MotorDriver::instance().get(i);
        cJSON *m = cJSON_CreateObject();
        cJSON_AddStringToObject(m, "mode",
                                st.mode == MotorDriver::Mode::Pwm ? "pwm" : "digital");
        cJSON_AddStringToObject(m, "dir", dirToStr(st.dir));
        cJSON_AddNumberToObject(m, "speed", st.speed);
        cJSON_AddItemToArray(motors, m);
    }

    cJSON *servos = cJSON_AddArrayToObject(root, "servos");
    for (size_t i = 0; i < board::kServoCount; ++i) {
        cJSON_AddItemToArray(servos, cJSON_CreateNumber(ServoDriver::instance().getAngle(i)));
    }

    cJSON *leds = cJSON_AddArrayToObject(root, "leds");
    for (size_t i = 0; i < board::kLedCount; ++i) {
        const auto st = LedDriver::instance().pixel(i);
        cJSON *p = cJSON_CreateObject();
        cJSON_AddStringToObject(p, "mode", ledModeToStr(st.mode));
        cJSON_AddNumberToObject(p, "r", st.r);
        cJSON_AddNumberToObject(p, "g", st.g);
        cJSON_AddNumberToObject(p, "b", st.b);
        cJSON_AddNumberToObject(p, "brightness", st.brightness);
        cJSON_AddNumberToObject(p, "speed", st.speed);
        cJSON_AddItemToArray(leds, p);
    }

    cJSON_AddStringToObject(root, "audio", AudioLoopback::stateName());
    return sendJson(req, root);
}

esp_err_t motorHandler(httpd_req_t *req)
{
    std::string body;
    if (readBody(req, body) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "body");
    }
    cJSON *json = cJSON_Parse(body.c_str());
    if (!json) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "json");
    }
    const cJSON *id = cJSON_GetObjectItem(json, "id");
    const cJSON *dir = cJSON_GetObjectItem(json, "dir");
    const cJSON *mode = cJSON_GetObjectItem(json, "mode");
    const cJSON *speed = cJSON_GetObjectItem(json, "speed");
    if (!cJSON_IsNumber(id) || !cJSON_IsString(dir)) {
        cJSON_Delete(json);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "fields");
    }
    const size_t index = static_cast<size_t>(id->valueint);
    const MotorDriver::Dir d = parseDir(dir->valuestring);
    const bool use_pwm =
        cJSON_IsString(mode) && mode->valuestring && std::strcmp(mode->valuestring, "pwm") == 0;
    esp_err_t err = ESP_OK;
    if (use_pwm) {
        const uint8_t spd = cJSON_IsNumber(speed) ? static_cast<uint8_t>(speed->valueint) : 60;
        err = MotorDriver::instance().setPwm(index, d, spd);
    } else {
        err = MotorDriver::instance().setDigital(index, d);
    }
    cJSON_Delete(json);
    if (err != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "motor");
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

esp_err_t motorStopAllHandler(httpd_req_t *req)
{
    MotorDriver::instance().stopAll();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

esp_err_t servoHandler(httpd_req_t *req)
{
    std::string body;
    if (readBody(req, body) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "body");
    }
    cJSON *json = cJSON_Parse(body.c_str());
    if (!json) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "json");
    }
    const cJSON *id = cJSON_GetObjectItem(json, "id");
    const cJSON *angle = cJSON_GetObjectItem(json, "angle");
    if (!cJSON_IsNumber(id) || !cJSON_IsNumber(angle)) {
        cJSON_Delete(json);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "fields");
    }
    esp_err_t err =
        ServoDriver::instance().setAngle(static_cast<size_t>(id->valueint), angle->valueint);
    cJSON_Delete(json);
    if (err != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "servo");
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

esp_err_t servoCenterHandler(httpd_req_t *req)
{
    ServoDriver::instance().centerAll();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

esp_err_t ledHandler(httpd_req_t *req)
{
    std::string body;
    if (readBody(req, body) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "body");
    }
    cJSON *json = cJSON_Parse(body.c_str());
    if (!json) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "json");
    }

    const cJSON *mode = cJSON_GetObjectItem(json, "mode");
    if (!cJSON_IsString(mode) || !mode->valuestring) {
        cJSON_Delete(json);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "fields");
    }

    // ids: [0,1] 或 id: 0；都不给则作用于全部灯珠
    uint32_t mask = 0;
    const cJSON *ids = cJSON_GetObjectItem(json, "ids");
    const cJSON *id = cJSON_GetObjectItem(json, "id");
    if (cJSON_IsArray(ids)) {
        const cJSON *el = nullptr;
        cJSON_ArrayForEach(el, ids)
        {
            if (cJSON_IsNumber(el) && el->valueint >= 0 &&
                el->valueint < static_cast<int>(board::kLedCount)) {
                mask |= 1u << el->valueint;
            }
        }
    } else if (cJSON_IsNumber(id) && id->valueint >= 0 &&
               id->valueint < static_cast<int>(board::kLedCount)) {
        mask = 1u << id->valueint;
    } else {
        mask = (1u << board::kLedCount) - 1u;
    }
    if (mask == 0) {
        cJSON_Delete(json);
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "ids");
    }

    auto clamp100 = [](const cJSON *v, int def) -> uint8_t {
        int n = cJSON_IsNumber(v) ? v->valueint : def;
        if (n < 0) {
            n = 0;
        }
        if (n > 100) {
            n = 100;
        }
        return static_cast<uint8_t>(n);
    };
    auto clamp255 = [](const cJSON *v, int def) -> uint8_t {
        int n = cJSON_IsNumber(v) ? v->valueint : def;
        if (n < 0) {
            n = 0;
        }
        if (n > 255) {
            n = 255;
        }
        return static_cast<uint8_t>(n);
    };

    const uint8_t r = clamp255(cJSON_GetObjectItem(json, "r"), 255);
    const uint8_t g = clamp255(cJSON_GetObjectItem(json, "g"), 0);
    const uint8_t b = clamp255(cJSON_GetObjectItem(json, "b"), 0);
    const uint8_t brightness = clamp100(cJSON_GetObjectItem(json, "brightness"), 100);
    const uint8_t speed = clamp100(cJSON_GetObjectItem(json, "speed"), 50);

    esp_err_t err = LedDriver::instance().setMask(mask, parseLedMode(mode->valuestring), r, g, b,
                                                  brightness, speed);
    cJSON_Delete(json);
    if (err != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "led");
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

esp_err_t audioPlayHandler(httpd_req_t *req)
{
    std::string body;
    if (req->content_len > 0 && readBody(req, body) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "body");
    }
    const esp_err_t err = AudioLoopback::playEmbeddedWav();
    if (err == ESP_ERR_INVALID_STATE) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "busy");
    }
    if (err != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "play");
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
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
    return httpd_resp_send(req, "{\"ok\":true}", HTTPD_RESP_USE_STRLEN);
}

// MJPEG 必须异步：阻塞式 while 会占死整个 httpd，/api/status 无法返回，
// 页面就会一直停在打开前的「未供电（GPIO40 低）」，而画面其实已经在推流。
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
    while (res == ESP_OK && UsbCamera::instance().powered()) {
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
    cfg.stack_size = 10 * 1024;
    cfg.max_open_sockets = 10;
    cfg.lru_purge_enable = true;
    cfg.max_uri_handlers = 16;
    cfg.uri_match_fn = httpd_uri_match_wildcard;
    ESP_ERROR_CHECK(httpd_start(&s_httpd, &cfg));

    const httpd_uri_t routes[] = {
        {.uri = "/", .method = HTTP_GET, .handler = indexHandler, .user_ctx = nullptr},
        {.uri = "/api/status", .method = HTTP_GET, .handler = statusHandler, .user_ctx = nullptr},
        {.uri = "/api/motor", .method = HTTP_POST, .handler = motorHandler, .user_ctx = nullptr},
        {.uri = "/api/motor/stop_all",
         .method = HTTP_POST,
         .handler = motorStopAllHandler,
         .user_ctx = nullptr},
        {.uri = "/api/servo", .method = HTTP_POST, .handler = servoHandler, .user_ctx = nullptr},
        {.uri = "/api/servo/center",
         .method = HTTP_POST,
         .handler = servoCenterHandler,
         .user_ctx = nullptr},
        {.uri = "/api/led", .method = HTTP_POST, .handler = ledHandler, .user_ctx = nullptr},
        {.uri = "/api/audio/play",
         .method = HTTP_POST,
         .handler = audioPlayHandler,
         .user_ctx = nullptr},
        {.uri = "/api/camera",
         .method = HTTP_POST,
         .handler = cameraPowerHandler,
         .user_ctx = nullptr},
        {.uri = "/stream", .method = HTTP_GET, .handler = streamHandler, .user_ctx = nullptr},
    };
    for (const auto &r : routes) {
        ESP_ERROR_CHECK(httpd_register_uri_handler(s_httpd, &r));
    }

    started_ = true;
    ESP_LOGI(TAG, "HTTP ready at http://192.168.4.1/");
    return ESP_OK;
}
