#pragma once

#include "board_config.hpp"
#include "drive_controller.hpp"
#include "speaker.hpp"
#include "web_page.hpp"
#include "wifi_sta.hpp"
#include "cJSON.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include <cstdio>
#include <cstring>
#include <vector>

class HttpServer
{
public:
    HttpServer() = default;
    ~HttpServer() { stop(); }

    esp_err_t start(WifiSta *wifi)
    {
        if (server_ != nullptr)
        {
            return ESP_ERR_INVALID_STATE;
        }
        wifi_ = wifi;

        httpd_config_t config = HTTPD_DEFAULT_CONFIG();
        config.max_open_sockets = 7;
        config.lru_purge_enable = true;
        config.recv_wait_timeout = 5;
        config.send_wait_timeout = 5;
        config.stack_size = 8192;

        esp_err_t ret = httpd_start(&server_, &config);
        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG, "httpd_start failed: %s", esp_err_to_name(ret));
            return ret;
        }

        const httpd_uri_t routes[] = {
            {.uri = "/", .method = HTTP_GET, .handler = rootGet, .user_ctx = this},
            {.uri = "/api/status", .method = HTTP_GET, .handler = statusGet, .user_ctx = this},
            {.uri = "/api/drive", .method = HTTP_POST, .handler = drivePost, .user_ctx = this},
            {.uri = "/api/audio/start", .method = HTTP_POST, .handler = audioStartPost, .user_ctx = this},
            {.uri = "/api/audio", .method = HTTP_POST, .handler = audioPost, .user_ctx = this},
            {.uri = "/api/audio/stop", .method = HTTP_POST, .handler = audioStopPost, .user_ctx = this},
            // Future camera: GET /api/camera/stream (MJPEG)
        };

        for (const auto &r : routes)
        {
            ESP_ERROR_CHECK(httpd_register_uri_handler(server_, &r));
        }

        ESP_LOGI(TAG, "HTTP API on port %d", config.server_port);
        return ESP_OK;
    }

    void stop()
    {
        if (server_ != nullptr)
        {
            httpd_stop(server_);
            server_ = nullptr;
        }
    }

private:
    static constexpr const char *TAG = "HttpServer";
    static constexpr size_t kMaxJson = 256;
    static constexpr size_t kAudioChunk = 2048;

    httpd_handle_t server_ = nullptr;
    WifiSta *wifi_ = nullptr;

    static void jsonOk(httpd_req_t *req)
    {
        httpd_resp_set_type(req, "application/json");
        httpd_resp_sendstr(req, "{\"ok\":true}");
    }

    static esp_err_t rootGet(httpd_req_t *req)
    {
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        httpd_resp_set_hdr(req, "Cache-Control", "no-store");
        httpd_resp_send(req, kWebPageIndex, HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }

    static esp_err_t statusGet(httpd_req_t *req)
    {
        auto *self = static_cast<HttpServer *>(req->user_ctx);
        auto &drive = DriveController::instance();
        auto &spk = Speaker::instance();
        Twist t = drive.lastTwist();

        const char *ip = (self && self->wifi_ && self->wifi_->isConnected()) ? self->wifi_->ipAddress() : "";

        char json[320];
        snprintf(json, sizeof(json),
                 "{\"ip\":\"%s\",\"drive_active\":%s,\"speaking\":%s,"
                 "\"twist\":{\"vx\":%.3f,\"vy\":%.3f,\"omega\":%.3f},"
                 "\"audio_hz\":%d,\"wheels\":3,\"camera\":false}",
                 ip,
                 drive.isActive() ? "true" : "false",
                 spk.isSpeaking() ? "true" : "false",
                 static_cast<double>(t.vx),
                 static_cast<double>(t.vy),
                 static_cast<double>(t.omega),
                 board::kAudioSampleRate);

        httpd_resp_set_type(req, "application/json");
        httpd_resp_set_hdr(req, "Cache-Control", "no-store");
        httpd_resp_sendstr(req, json);
        return ESP_OK;
    }

    static bool readBody(httpd_req_t *req, char *buf, size_t max_len)
    {
        if (req->content_len <= 0 || static_cast<size_t>(req->content_len) >= max_len)
        {
            return false;
        }
        int remaining = req->content_len;
        int offset = 0;
        while (remaining > 0)
        {
            int n = httpd_req_recv(req, buf + offset, remaining);
            if (n <= 0)
            {
                if (n == HTTPD_SOCK_ERR_TIMEOUT)
                {
                    httpd_resp_send_408(req);
                }
                return false;
            }
            offset += n;
            remaining -= n;
        }
        buf[offset] = '\0';
        return true;
    }

    static esp_err_t drivePost(httpd_req_t *req)
    {
        char body[kMaxJson];
        if (!readBody(req, body, kMaxJson))
        {
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "bad body");
            return ESP_FAIL;
        }

        cJSON *root = cJSON_Parse(body);
        if (!root)
        {
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "invalid json");
            return ESP_FAIL;
        }

        const cJSON *stop = cJSON_GetObjectItemCaseSensitive(root, "stop");
        if (cJSON_IsTrue(stop))
        {
            DriveController::instance().stop();
            cJSON_Delete(root);
            jsonOk(req);
            return ESP_OK;
        }

        Twist twist{};
        const cJSON *vx = cJSON_GetObjectItemCaseSensitive(root, "vx");
        const cJSON *vy = cJSON_GetObjectItemCaseSensitive(root, "vy");
        const cJSON *omega = cJSON_GetObjectItemCaseSensitive(root, "omega");
        if (cJSON_IsNumber(vx))
        {
            twist.vx = static_cast<float>(vx->valuedouble);
        }
        if (cJSON_IsNumber(vy))
        {
            twist.vy = static_cast<float>(vy->valuedouble);
        }
        if (cJSON_IsNumber(omega))
        {
            twist.omega = static_cast<float>(omega->valuedouble);
        }
        cJSON_Delete(root);

        if (twist.vx == 0.f && twist.vy == 0.f && twist.omega == 0.f)
        {
            DriveController::instance().stop();
        }
        else
        {
            DriveController::instance().setTwist(twist);
        }

        jsonOk(req);
        return ESP_OK;
    }

    static esp_err_t audioStartPost(httpd_req_t *req)
    {
        if (!Speaker::instance().beginSession())
        {
            httpd_resp_set_status(req, "409 Conflict");
            httpd_resp_send(req, "busy", HTTPD_RESP_USE_STRLEN);
            return ESP_FAIL;
        }
        jsonOk(req);
        return ESP_OK;
    }

    static esp_err_t audioStopPost(httpd_req_t *req)
    {
        auto &spk = Speaker::instance();
        spk.requestStop();
        spk.endSession();
        jsonOk(req);
        return ESP_OK;
    }

    // Body: raw little-endian mono int16 PCM @ board::kAudioSampleRate
    // Requires an active shout session (/api/audio/start).
    static esp_err_t audioPost(httpd_req_t *req)
    {
        auto &spk = Speaker::instance();
        if (!spk.isSpeaking() || spk.stopRequested())
        {
            httpd_resp_set_status(req, "409 Conflict");
            httpd_resp_send(req, "not speaking", HTTPD_RESP_USE_STRLEN);
            return ESP_FAIL;
        }

        std::vector<uint8_t> buf(kAudioChunk);
        std::vector<int16_t> samples;
        samples.reserve(kAudioChunk / 2 + 1);

        uint8_t odd = 0;
        bool has_odd = false;
        int remaining = req->content_len;

        auto ingest = [&](const uint8_t *data, size_t n) {
            samples.clear();
            size_t i = 0;
            if (has_odd && n > 0)
            {
                samples.push_back(static_cast<int16_t>(odd | (data[0] << 8)));
                i = 1;
                has_odd = false;
            }
            for (; i + 1 < n; i += 2)
            {
                samples.push_back(static_cast<int16_t>(data[i] | (data[i + 1] << 8)));
            }
            if (i < n)
            {
                odd = data[i];
                has_odd = true;
            }
            if (!samples.empty() && !spk.writePcm16(samples.data(), samples.size()))
            {
                return false;
            }
            return true;
        };

        if (remaining > 0)
        {
            while (remaining > 0 && spk.isSpeaking() && !spk.stopRequested())
            {
                const int want = remaining > static_cast<int>(buf.size()) ? static_cast<int>(buf.size()) : remaining;
                int n = httpd_req_recv(req, reinterpret_cast<char *>(buf.data()), want);
                if (n <= 0)
                {
                    if (n == HTTPD_SOCK_ERR_TIMEOUT)
                    {
                        continue;
                    }
                    break;
                }
                remaining -= n;
                if (!ingest(buf.data(), static_cast<size_t>(n)))
                {
                    break;
                }
            }
        }
        else
        {
            // Chunked / unknown length
            while (spk.isSpeaking() && !spk.stopRequested())
            {
                int n = httpd_req_recv(req, reinterpret_cast<char *>(buf.data()), buf.size());
                if (n == 0)
                {
                    break;
                }
                if (n < 0)
                {
                    if (n == HTTPD_SOCK_ERR_TIMEOUT)
                    {
                        continue;
                    }
                    break;
                }
                if (!ingest(buf.data(), static_cast<size_t>(n)))
                {
                    break;
                }
            }
        }

        jsonOk(req);
        return ESP_OK;
    }
};
