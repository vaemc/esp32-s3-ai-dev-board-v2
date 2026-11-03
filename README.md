# ESP32-S3 AI 开发板 · 官方例程合集

本仓库面向 **ESP32-S3 AI 开发板**（建议规格：ESP32-S3 **N16R8**，16MB Flash + 8MB Octal PSRAM），提供三套可直接烧录的 ESP-IDF 示例，覆盖板载外设从「点亮验证」到「语音对话 / 运动控制」的完整路径。

板子能力概览：

| 能力 | 说明 |
|------|------|
| USB 摄像头 | USB OTG Host + UVC（MJPEG），GPIO19/20 |
| 麦克风 | 独立 I2S 采集，可做语音唤醒与对话 |
| 扬声器 | NS4168 I2S 功放，可播 TTS / 远程喊话 |
| 四路电机 | 双脚控制（高低电平或 PWM），适合小车 / 履带 |
| 七路扩展 | 舵机（或同脚位传感器）驱动，适合机械臂 / 云台 |

```
esp32-s3-ai-dev-board/
├── esp32-s3-ai-dev-board-test-idf/           # 综合硬件自检（推荐先跑）
├── esp32-s3-ai-dev-board-omni-wheel-idf/     # 三轮全向轮网页遥控 + 喊话
└── esp32-s3-ai-dev-board-xiaozhi-esp32-idf/  # 小智 AI 语音对话 + 看图问答
```

---

## 预编译固件（可直接烧录）

不想搭 ESP-IDF 环境时，可直接烧录仓库里已经打包好的合并固件（含 bootloader / 分区表 / app，从地址 **`0x0`** 整片写入）：

| 示例 | 固件文件 | 大小约 |
|------|----------|--------|
| 综合硬件测试 | [`esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin`](esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin) | ~1.1 MB |
| 小智 AI 语音助手 | [`esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin`](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin) | ~8.6 MB |

> `omni-wheel-idf` 暂未附带预编译包，需本地 `idf.py build flash`。

### 命令行烧录（esptool）

把 `PORT` 换成实际串口（如 `/dev/ttyUSB0`、`COM3`），并确认烧录口是 **UART**（USB 摄像头占用 OTG 时不要用 USB-JTAG）：

```bash
# 综合硬件测试
esptool.py --chip esp32s3 -p PORT -b 921600 write_flash 0x0 \
  esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin

# 小智 AI
esptool.py --chip esp32s3 -p PORT -b 921600 write_flash 0x0 \
  esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin
```

也可使用乐鑫 **Flash Download Tool**：芯片选 ESP32-S3，勾选 SPI FLASH，地址填 `0x0`，选择对应 `.bin` 后开始。

烧录完成后的使用方式与下文各示例「快速开始」一致（test 连 SoftAP 打开网页；xiaozhi 按小智流程配网对话）。

---

## 三个示例怎么选

| 示例 | 定位 | 适合谁 | 主要用到的外设 |
|------|------|--------|----------------|
| [test-idf](#1-综合硬件测试--esp32-s3-ai-dev-board-test-idf) | 开箱自检 / 外设调试台 | 刚拿到板子、对接硬件、排查接线 | 四路电机、七路舵机、USB 摄像头 |
| [omni-wheel-idf](#2-三轮全向轮遥控--esp32-s3-ai-dev-board-omni-wheel-idf) | 局域网网页控制的全向轮小车 | 做机器人底盘、运动学、远程喊话 | 三路电机 + 扬声器 |
| [xiaozhi-esp32-idf](#3-小智-ai-语音助手--esp32-s3-ai-dev-board-xiaozhi-esp32-idf) | 离线唤醒 + 大模型语音对话 | 做 AI 语音入口、看图问答、MCP 控物 | 麦克风、扬声器、USB 摄像头 |

建议顺序：**先 `test-idf` 确认电机 / 舵机 / 摄像头都正常**，再按需求进入全向轮或小智例程。

---

## 1. 综合硬件测试 · `esp32-s3-ai-dev-board-test-idf`

**作用：** 把开发板当成「带网页的调试台」。板子开 SoftAP，手机/电脑连上后打开浏览器，用三个 Tab 分别测电机、舵机、USB 摄像头，无需改代码就能验证硬件是否工作。

### 能做什么

- **四路电机**：高低电平正反转，或 PWM 单独调速（两种模式分开，避免混用）
- **七路舵机**：0°–180° 独立控制，一键回中（同组 GPIO 也可改接传感器，视你的扩展方案而定）
- **USB UVC 摄像头**：插入 Full-Speed MJPEG 摄像头后实时预览（MJPEG 流）

### 快速开始

**方式 A · 直接烧预编译包**（无需编译）：见上文 [预编译固件](#预编译固件可直接烧录)，烧录  
`esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin`。

**方式 B · 源码编译：**

```bash
cd esp32-s3-ai-dev-board-test-idf
idf.py set-target esp32s3
idf.py build flash monitor
```

1. 连接 Wi-Fi：`ESP32-S3-AI-Board`（开放网络，无密码）
2. 浏览器打开：http://192.168.4.1/
3. 串口监控请走 **UART**（USB-Serial-JTAG 已关闭，GPIO19/20 留给 USB Host）

更完整的引脚表、HTTP API 见该目录下 [README.md](esp32-s3-ai-dev-board-test-idf/README.md)。

---

## 2. 三轮全向轮遥控 · `esp32-s3-ai-dev-board-omni-wheel-idf`

**作用：** 演示「运动控制 + 局域网交互」。固件接入三路电机做 **120° 三轮全向** 底盘，浏览器里用摇杆平移、按键原地旋转，并可把电脑/手机麦克风声音推到板载扬声器远程喊话。控制面与媒体面分离，后续可扩展摄像头预览。

### 能做什么

- 全向平移（前/后/左/右及斜向）+ 原地旋转，可叠加
- REST API：`/api/drive`、`/api/audio/*`、`/api/status`
- 指令超时约 350 ms 自动停车（断流 failsafe）
- 浏览器 PCM 喊话 → NS4168 扬声器播放

### 快速开始

```bash
cd esp32-s3-ai-dev-board-omni-wheel-idf
idf.py set-target esp32s3
idf.py build flash monitor
```

设备以 STA 模式连入你配置的 Wi-Fi（见 `main/wifi_sta.hpp`），串口打印 `http://<ip>/` 后用浏览器打开控制页。

架构与引脚细节见 [README.md](esp32-s3-ai-dev-board-omni-wheel-idf/README.md)。

> 本例默认使用电机 A/B/C 三路；电机 D（GPIO2 / GPIO17）未参与全向解算。若要做四驱或其它底盘，可基于本例改运动学与引脚映射。

---

## 3. 小智 AI 语音助手 · `esp32-s3-ai-dev-board-xiaozhi-esp32-idf`

**作用：** 把开发板变成 **语音交互入口**。基于开源 [小智 XiaoZhi](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/README_zh.md) 固件，已适配本板的麦克风、扬声器和 USB 摄像头：支持离线唤醒、大模型语音对话，并可通过 MCP 调用 `self.camera.take_photo` 看图问答。

### 能做什么

- 麦克风采集 + 扬声器播报（simplex I2S）
- 离线语音唤醒、WebSocket / MQTT+UDP 云端对话
- USB UVC 摄像头拍照，供 AI「看见」周围环境
- 设备端 MCP：音量、GPIO、电机等扩展控制入口（可按需继续接本板电机/舵机）

本仓库中的板级适配目录：

`main/boards/esp32-s3-ai-dev-board/`

### 快速开始

**方式 A · 直接烧预编译包**（无需编译）：见上文 [预编译固件](#预编译固件可直接烧录)，烧录  
`esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin`。

**方式 B · 源码编译**（需 **ESP-IDF ≥ 6.0.1**，推荐 **v6.1**）：

```bash
cd esp32-s3-ai-dev-board-xiaozhi-esp32-idf
# 先 source 对应 IDF 环境
python3 scripts/build.py esp32-s3-ai-dev-board
idf.py -p /dev/ttyUSB0 flash monitor
```

烧录与日志请走 **UART**；摄像头占用板载 USB OTG（GPIO19/20），勿与 USB-JTAG 控制台抢口。摄像头可热插拔，建议在让 AI「看一看」之前先插好。

板级说明见 [boards/esp32-s3-ai-dev-board/README.md](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/main/boards/esp32-s3-ai-dev-board/README.md)，小智总览见 [README_zh.md](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/README_zh.md)。

---

## 硬件引脚速查（三例共用）

### 电机（四路 · L9110S 一类双脚驱动）

| 电机 | IN1 | IN2 | test-idf | omni-wheel |
|------|-----|-----|----------|------------|
| A / Wheel0 | GPIO13 | GPIO14 | ✓ | ✓ |
| B / Wheel1 | GPIO21 | GPIO47 | ✓ | ✓ |
| C / Wheel2 | GPIO48 | GPIO1 | ✓ | ✓ |
| D | GPIO2 | GPIO17 | ✓ | （未用） |

### 七路舵机 / 扩展 IO（test-idf）

| 通道 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|------|---|---|---|---|---|---|---|
| GPIO | 4 | 5 | 6 | 7 | 15 | 16 | 38 |

默认作舵机（MCPWM 50 Hz，500–2500 µs ↔ 0–180°）；同一组脚也可按你的原理图改接传感器。

### 音频

| 功能 | GPIO |
|------|------|
| MIC SD / SCK / WS | 18 / 8 / 3 |
| SPK DOUT / BCLK / LRCK | 9 / 10 / 11 |
| NS4168 CTRL | 12（拉高 ≈ 右声道） |

麦克风在 **xiaozhi** 例程中使用；扬声器在 **omni-wheel**（喊话）与 **xiaozhi**（TTS）中使用。

### USB 摄像头（OTG Host）

| 信号 | GPIO |
|------|------|
| DM | 19 |
| DP | 20 |

需 Full-Speed 兼容的 UVC MJPEG 摄像头。启用 Host 后控制台改走 UART。常见线序（1.25-5P）：`5V · DM · DP · GND · GND`。

---

## 环境与依赖

| 示例 | 推荐 ESP-IDF | 备注 |
|------|--------------|------|
| test-idf | **v6.1**（≥ 5.0 可试） | Component：`espressif/usb_host_uvc` |
| omni-wheel-idf | 与 test 相近即可 | STA Wi-Fi，内嵌控制页 |
| xiaozhi-esp32-idf | **≥ 6.0.1，推荐 6.1** | 不支持 IDF 5.x；用 `scripts/build.py` 选板 |

公共约定：

- 目标芯片：`esp32s3`
- 构建产物、`managed_components/`、`sdkconfig` 等本地文件已被根目录 `.gitignore` 忽略；各示例旁命名的发布用 `.bin` 除外，可随仓库分发
- 涉及 USB 摄像头的固件：**日志口用 UART，摄像头口用 OTG**

---

## 学习路径建议

1. **`test-idf`**：确认电机正反转、舵机摆角、摄像头预览都正常。  
2. **`omni-wheel-idf`**：接三轮全向底盘，体验网页遥控与远程喊话。  
3. **`xiaozhi-esp32-idf`**：配网后体验语音唤醒、对话，以及「看一看」拍照问答；再按需把电机/舵机接到 MCP 工具链，做成可对话的机器人。

各子目录 README 含更细的模块划分、HTTP API 与排错说明，开发时以对应目录文档为准。
