#pragma once

#include "MotorDriver.hpp"
#include "WebPage.hpp"
#include "WifiSta.hpp"
#include "esp_http_server.h"
#include "esp_log.h"
#include <cstdio>
#include <cstring>
#include <string>

class HttpServer
{
public:
    HttpServer() : server_(nullptr) {}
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

        esp_err_t ret = httpd_start(&server_, &config);
        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to start HTTP server: %s", esp_err_to_name(ret));
            return ret;
        }

        httpd_uri_t root = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = rootGetHandler,
            .user_ctx = this,
        };
        httpd_uri_t motor = {
            .uri = "/motor",
            .method = HTTP_POST,
            .handler = motorPostHandler,
            .user_ctx = this,
        };
        httpd_uri_t status = {
            .uri = "/status",
            .method = HTTP_GET,
            .handler = statusGetHandler,
            .user_ctx = this,
        };

        ESP_ERROR_CHECK(httpd_register_uri_handler(server_, &root));
        ESP_ERROR_CHECK(httpd_register_uri_handler(server_, &motor));
        ESP_ERROR_CHECK(httpd_register_uri_handler(server_, &status));

        ESP_LOGI(TAG, "HTTP server started on port %d", config.server_port);
        return ESP_OK;
    }

    void stop()
    {
        if (server_ != nullptr)
        {
            httpd_stop(server_);
            server_ = nullptr;
            ESP_LOGI(TAG, "HTTP server stopped");
        }
    }

private:
    static constexpr const char *TAG = "HttpServer";
    static constexpr size_t kMaxPost = 64;

    httpd_handle_t server_;
    WifiSta *wifi_ = nullptr;

    static bool readPostBody(httpd_req_t *req, char *content, size_t max_len)
    {
        int content_len = req->content_len;
        if (content_len <= 0 || static_cast<size_t>(content_len) >= max_len)
        {
            return false;
        }

        int remaining = content_len;
        int offset = 0;
        while (remaining > 0)
        {
            int ret = httpd_req_recv(req, content + offset, remaining);
            if (ret <= 0)
            {
                if (ret == HTTPD_SOCK_ERR_TIMEOUT)
                {
                    httpd_resp_send_408(req);
                }
                return false;
            }
            offset += ret;
            remaining -= ret;
        }
        content[content_len] = '\0';
        return true;
    }

    static MotorDirection parseDirection(const char *token)
    {
        if (std::strcmp(token, "fwd") == 0 || std::strcmp(token, "forward") == 0)
        {
            return MotorDirection::Forward;
        }
        if (std::strcmp(token, "rev") == 0 || std::strcmp(token, "reverse") == 0)
        {
            return MotorDirection::Reverse;
        }
        return MotorDirection::Stop;
    }

    static bool applyCommand(const char *cmd)
    {
        auto &motors = MotorDriver::instance();

        if (std::strncmp(cmd, "all-", 4) == 0)
        {
            motors.setAll(parseDirection(cmd + 4));
            return true;
        }

        // "<n>-fwd|rev|stop"
        if (cmd[0] >= '1' && cmd[0] <= '4' && cmd[1] == '-')
        {
            size_t index = static_cast<size_t>(cmd[0] - '1');
            return motors.setMotor(index, parseDirection(cmd + 2));
        }

        return false;
    }

    static esp_err_t rootGetHandler(httpd_req_t *req)
    {
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        httpd_resp_set_hdr(req, "Cache-Control", "no-store");
        httpd_resp_send(req, kWebPageIndex, HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }

    static esp_err_t motorPostHandler(httpd_req_t *req)
    {
        char content[kMaxPost];
        if (!readPostBody(req, content, kMaxPost))
        {
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "bad body");
            return ESP_FAIL;
        }

        ESP_LOGI(TAG, "POST /motor: %s", content);

        if (!applyCommand(content))
        {
            httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "unknown command");
            return ESP_FAIL;
        }

        httpd_resp_sendstr(req, "ok");
        return ESP_OK;
    }

    static esp_err_t statusGetHandler(httpd_req_t *req)
    {
        HttpServer *self = static_cast<HttpServer *>(req->user_ctx);
        auto &motors = MotorDriver::instance();

        char json[256];
        const char *ip = (self && self->wifi_ && self->wifi_->isConnected()) ? self->wifi_->ipAddress() : "";

        snprintf(json, sizeof(json),
                 "{\"ip\":\"%s\",\"motors\":[\"%s\",\"%s\",\"%s\",\"%s\"]}",
                 ip,
                 MotorDriver::directionName(motors.getMotor(0)),
                 MotorDriver::directionName(motors.getMotor(1)),
                 MotorDriver::directionName(motors.getMotor(2)),
                 MotorDriver::directionName(motors.getMotor(3)));

        httpd_resp_set_type(req, "application/json");
        httpd_resp_set_hdr(req, "Cache-Control", "no-store");
        httpd_resp_sendstr(req, json);
        return ESP_OK;
    }
};
