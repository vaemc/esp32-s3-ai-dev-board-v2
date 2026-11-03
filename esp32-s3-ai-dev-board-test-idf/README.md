# ESP32-S3 AI Dev Board · 综合测试示例

ESP-IDF **v6.1** C++ 工程：通过板载 SoftAP 打开网页，分三个 Tab 测试 **四路电机**、**七路舵机**、**USB UVC 摄像头预览**。

## 功能

| Tab | 能力 |
|-----|------|
| 电机 | A/B/C/D：**高低电平**正反转，或 **PWM** 单独调速（两模式分开） |
| 舵机 | 7 路独立角度 0°–180°，一键回中 |
| 摄像头 | USB UVC MJPEG 实时预览（参考 `esp32-s3-usb-camera-stream`） |

## 快速开始

```bash
get_idf_v6.1
cd /path/to/esp32-s3-ai-dev-board-test-idf
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

1. 手机/电脑连接 Wi-Fi：`ESP32-S3-AI-Board`（开放网络，无密码）
2. 浏览器打开：http://192.168.4.1/
3. 插入 USB 摄像头后切换到「摄像头」Tab 预览

> 控制台走 UART（USB-Serial-JTAG 已关闭，以便 GPIO19/20 作 USB OTG Host）。

## 硬件引脚

### 电机（双脚控制）

两种模式分开（网页上也分两组按钮）：

| 模式 | 正转 | 反转 | 停止 |
|------|------|------|------|
| 高低电平 | IN1=1 IN2=0 | IN1=0 IN2=1 | IN1=0 IN2=0 |
| PWM 调速 | IN1=PWM IN2=0 | IN1=0 IN2=PWM | 双低 |

| 电机 | IN1 | IN2 |
|------|-----|-----|
| A | GPIO13 | GPIO14 |
| B | GPIO21 | GPIO47 |
| C | GPIO48 | GPIO1 |
| D | GPIO2 | GPIO17 |

PWM：LEDC 20 kHz，10-bit。

### 舵机

| 舵机 | GPIO |
|------|------|
| 1–7 | 4, 5, 6, 7, 15, 16, 38 |

驱动：MCPWM 50 Hz，脉宽 500–2500 µs 对应 0–180°。上电默认 90°。

### USB 摄像头

| 信号 | GPIO |
|------|------|
| DM | 19 |
| DP | 20 |

需 Full-Speed 兼容的 UVC（MJPEG）摄像头；帧缓冲优先放 PSRAM。

## 模块结构

```
main/
  app_main.cpp       启动入口
  board_pins.hpp     引脚与 SoftAP 配置（唯一硬件真相）
  motor_driver.*     四路电机 LEDC
  servo_driver.*     七路舵机 MCPWM
  usb_camera.*       USB Host + UVC 拉流
  wifi_ap.*          SoftAP
  web_server.*       HTTP API + MJPEG
  web_ui.hpp         现代化三 Tab 控制页
```

## HTTP API

| 方法 | 路径 | 说明 |
|------|------|------|
| GET | `/` | 控制网页 |
| GET | `/api/status` | 电机/舵机/摄像头状态 JSON |
| POST | `/api/motor` | 数字：`{"id":0-3,"mode":"digital","dir":"fwd\|rev\|stop"}`；PWM：`{"id":0-3,"mode":"pwm","dir":"...","speed":0-100}` |
| POST | `/api/motor/stop_all` | 全部停止 |
| POST | `/api/servo` | `{"id":0-6,"angle":0-180}` |
| POST | `/api/servo/center` | 全部 90° |
| GET | `/stream` | MJPEG 流 |

## 依赖

- ESP-IDF ≥ 5.0（本工程按 **6.1** 验证）
- Component Manager：`espressif/usb_host_uvc`
- 目标芯片：ESP32-S3 **N16R8**（16MB Flash + 8MB **Octal** PSRAM）

## 注意

- GPIO1 / GPIO2 为 strapping 相关脚，电机占用时请保证上电电平符合启动要求。
- SoftAP 无外网，网页为内嵌静态资源，无需 CDN。
- 摄像头线序（常见 1.25-5P）：`5V · DM · DP · GND · GND`。
