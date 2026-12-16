# ESP32-S3 AI Dev Board · 综合测试示例

ESP-IDF **v6.1** C++ 工程：通过板载 SoftAP 打开网页，分五个 Tab 测试 **四路电机**、**七路舵机**、**USB UVC 摄像头预览**、**WS2812B 灯珠**、**音频**。网页「音频」Tab 点 **「播放测试音」** 会播放「欢迎使用ESP32 AI开发板」；另支持 **BOOT0 按住录音 / 松开播放**。

## 功能

| Tab | 能力 |
|-----|------|
| 电机 | A/B/C/D：**高低电平**正反转，或 **PWM** 单独调速（两模式分开） |
| 舵机 | 7 路独立角度 0°–180°，一键回中 |
| 摄像头 | USB UVC MJPEG 实时预览；点「打开摄像头」拉高 **GPIO40**（MOS 管供电）；不用时关闭，拉低 GPIO40，避免发烫 |
| 灯珠 | 板载 WS2812B ×2（GPIO39）：独立选灯、调颜色 / 模式 / 亮度 / 速度 |
| 音频 | 提示长按 **IO0** 录音、松开播放，测试麦克风和扬声器；点网页 **「播放测试音」** 会播放：「欢迎使用ESP32 AI开发板」（固件内嵌 16 kHz WAV，由 `assets/test.mp3` 转换） |

| 按键 | 能力 |
|------|------|
| BOOT0 (IO0) | 按住录音，松开播放（最长约 8s，16 kHz mono；I2S 与 xiaozhi 一致） |

## 快速开始

```bash
get_idf_v6.1
cd /path/to/esp32-s3-ai-dev-board-test-idf
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

不想编译时可直接烧根目录合并固件 `esp32-s3-ai-dev-board-test-idf.bin`（地址 `0x0`）：

```bash
esptool.py --chip esp32s3 -p PORT -b 921600 write_flash 0x0 \
  esp32-s3-ai-dev-board-test-idf.bin
```

1. 外接 **6–15V** 锂电池（推荐 2 节串联，最多 3 节）；USB **只烧录**。  
2. 手机/电脑连接 Wi-Fi：`ESP32-S3-AI-Board-XXXXXX`（开放网络，无密码；`XXXXXX` 为 SoftAP MAC 后 3 字节，多板可区分）  
3. 浏览器打开：http://192.168.4.1/  
4. 切换到「摄像头」Tab，点 **「打开摄像头」**（拉高 GPIO40）即可预览。**不用时请点「关闭摄像头」** 拉低 GPIO40 断电，避免发烫。舵机 Tab 可用「全部转动 / 全部停止」；「灯珠」Tab 可独立控制两颗 WS2812B；「音频」Tab 点 **「播放测试音」** 会播放「欢迎使用ESP32 AI开发板」，或按板载 IO0 录音回放；离开电机 Tab 会自动 `stop_all`

> 控制台走 UART（USB-Serial-JTAG 已关闭，以便 GPIO19/20 作 USB OTG Host）。

## 供电注意

- **USB 只能烧录 / 调试**，不给电机、舵机、板载 5V 供电。  
- 电机 / 舵机要动，必须外接 **6–15V** 锂电池：推荐 **2 节串联**，最多 **3 节串联**；**勿反接**。  
- 只插 USB 时程序可跑，但电机 / 舵机通常不动。

## 硬件引脚

### 电机布局（俯视，车头朝上）与双脚控制

```text
        前
  M1(FL)    M2(FR)
  M3(BL)    M4(BR)
        后
```

| 电机 | 位置 | 别名 | IN1 | IN2 |
|------|------|------|-----|-----|
| M1 | 左前 FL | A / Wheel0 | GPIO13 | GPIO14 |
| M2 | 右前 FR | B / Wheel1 | GPIO21 | GPIO47 |
| M3 | 左后 BL | C / Wheel2 | GPIO48 | GPIO1 |
| M4 | 右后 BR | D / Wheel3 | GPIO2 | GPIO17 |

两种模式分开（网页上也分两组按钮），由 L9110S 的 **IN1 / IN2** 控制：

**1. 高低电平正反转（与 `motor_driver.cpp` 一致）**

| IN1 | IN2 | 电机效果 |
|-----|-----|----------|
| HIGH | LOW | 正转（全速） |
| LOW | HIGH | 反转（全速） |
| LOW | LOW | 停止 |
| HIGH | HIGH | 停止 / 刹车（本固件不用） |

**2. PWM 调速（LEDC 20 kHz，10-bit）**

| 方向 | 固定为低 | 输出 PWM |
|------|----------|----------|
| 正转 | IN2 = LOW | IN1 = PWM |
| 反转 | IN1 = LOW | IN2 = PWM |
| 停止 | 双低 | — |

### 七路扩展 IO（舵机 / 其它外设）

| 通道 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|------|---|---|---|---|---|---|---|
| GPIO | 4 | 5 | 6 | 7 | 15 | 16 | 38 |

本固件默认按 **舵机** 驱动（MCPWM 50 Hz，500–2500 µs ↔ 0–180°，上电 90°）。  
同一组脚也可改接 **LCD / OLED、温湿度等传感器** 或其它模块（需自行改固件）。信号为 **3.3V**；扩展口 **5V 需外接 6–15V 动力电** 才有效。

接 **ST7789 240×240** 时：SCL / SDA / DC 必须接 **GPIO4 / 5 / 7**；RST / CS / BLK 默认同 GPIO6 / 15 / 16，也可 RST 接 5V、CS 接地、BLK 接 5V 省 IO。**VCC 按屏幕规格选 3.3V 或 5V**，不要接到 6–15V 电池。详细接法见仓库根目录 [`README.md`](../README.md)「屏幕怎么接」。烧 `xiaozhi-st7789-idf` 时不要再用本网页的舵机 Tab 硬控这些脚。

### USB 摄像头

| 信号 | GPIO |
|------|------|
| D− (DM) | 19 |
| D+ (DP) | 20 |
| 电源开关（MOS 管） | **40** |

摄像头 5V 由 **GPIO40** 经 MOS 管开关：**拉高才供电，拉低断电**。网页「摄像头」Tab 点「打开摄像头」拉高 GPIO40；点「关闭摄像头」或离开该 Tab 会拉低 GPIO40。**不用摄像头时必须关闭，拉低 GPIO40，防止摄像头发烫。**

板载端子为 **MX1.25**，线序：`5V · D− · D+ · GND`。  
需 Full-Speed 兼容的 UVC（MJPEG）摄像头；帧缓冲优先放 PSRAM。

### WS2812B 灯珠

| 项目 | 说明 |
|------|------|
| 数量 | 2 颗，单线串接 |
| 数据脚 | **GPIO39**（RMT） |
| 上电默认 | 灯珠 1 蓝色、灯珠 2 绿色 |

网页「灯珠」Tab 可给两颗灯配不同颜色与模式。实现见 `led_driver.*` / `led_strip_encoder.*`。

### 麦克风 / 扬声器 / BOOT0

| 信号 | GPIO |
|------|------|
| BOOT0 | 0（板载上拉，按下为低） |
| MIC SD / SCK / WS | 18 / 8 / 3 |
| SPK DOUT / BCLK / LRCK | 9 / 10 / 11 |
| NS4168 CTRL | 12（播放时拉高 ≈ 右声道；不播放时必须为低） |

**重点：** 功放不使用（没有在播放声音）时，CTRL 必须为低电平，NS4168 关断；只有播放声音时才把 GPIO12 拉高（约 3.3V，右声道）。该脚有 10k 上拉到 3.3V，悬空会被拉高，空闲时要输出低电平，不能只改成输入。

录音回放实现见 `audio_loopback.*`（对齐 xiaozhi `NoAudioCodecSimplex`）。网页「音频」Tab 点 **「播放测试音」** 会播放：「欢迎使用ESP32 AI开发板」。音源是 `assets/test.wav`（16 kHz / 16-bit / 单声道 PCM，由 `test.mp3` 转换后嵌入，板上不解码 MP3）。

## 模块结构

```
assets/
  test.mp3           原始测试音（不嵌入）；内容为「欢迎使用ESP32 AI开发板」
  test.wav           16 kHz / 16-bit / 单声道 PCM，嵌入固件；网页播放按钮播这段音
main/
  app_main.cpp       启动入口
  board_pins.hpp     引脚与 SoftAP 配置（唯一硬件真相）
  audio_loopback.*   BOOT0 按住录音 / 松开播放；网页播放「欢迎使用ESP32 AI开发板」
  motor_driver.*     四路电机：高低电平 + LEDC PWM
  servo_driver.*     七路舵机 MCPWM
  led_driver.*       WS2812B ×2（GPIO39，RMT）
  led_strip_encoder.* WS2812 时序编码器
  usb_camera.*       USB Host + UVC 拉流
  wifi_ap.*          SoftAP
  web_server.*       HTTP API + MJPEG
  web_ui.hpp         现代化五 Tab 控制页
```

## HTTP API

| 方法 | 路径 | 说明 |
|------|------|------|
| GET | `/` | 控制网页 |
| GET | `/api/status` | 电机/舵机/摄像头/灯珠/音频状态 JSON（含 `camera_powered` / `camera_connected` / `audio`） |
| POST | `/api/motor` | 数字：`{"id":0-3,"mode":"digital","dir":"fwd\|rev\|stop"}`；PWM：`{"id":0-3,"mode":"pwm","dir":"...","speed":0-100}` |
| POST | `/api/motor/stop_all` | 全部停止 |
| POST | `/api/servo` | `{"id":0-6,"angle":0-180}` |
| POST | `/api/servo/center` | 全部 90° |
| POST | `/api/led` | `{"id":0-1,"mode":"static\|breathing\|rainbow\|blink\|fade\|random\|off","r":0-255,"g":0-255,"b":0-255,"brightness":0-100,"speed":0-100}`；也可用 `ids:[0,1]` |
| POST | `/api/camera` | `{"on":true\|false}`：拉高 / 拉低 GPIO40（MOS 管给摄像头 5V） |
| POST | `/api/audio/play` | 播放固件内嵌 WAV，扬声器说出「欢迎使用ESP32 AI开发板」；忙时返回 `busy` |
| GET | `/stream` | MJPEG 流 |

## 依赖

- ESP-IDF **v6.1**（推荐；与仓库其它例程一致）
- Component Manager：`espressif/usb_host_uvc`
- 目标芯片：ESP32-S3 **N16R8**（16MB Flash + 8MB **Octal** PSRAM）

## 注意

- GPIO1 / GPIO2 为 strapping 相关脚，电机占用时请保证上电电平符合启动要求。
- SoftAP 无外网，网页为内嵌静态资源，无需 CDN。
- 摄像头 / 扬声器外接端子均为 **MX1.25**；摄像头线序：`5V · D− · D+ · GND`。摄像头 5V 由 **GPIO40 MOS 管**控制；不用时请拉低 GPIO40 断电，避免发烫。
- USB 只烧录；电机 / 舵机需外接 **6–15V** 锂电池（推荐 2 节串联，最多 3 节）。
