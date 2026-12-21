# ESP32-S3 AI Dev Board · 麦克纳姆轮遥控小车

ESP-IDF **v6.1** C++ 工程：板载 SoftAP 打开网页，支持 **十方向麦克纳姆运动**、**GPIO38 舵机**、**USB UVC 摄像头实时预览**。网页 UI 参考 `esp32-motor-drive-board-robot-arduino`，控制协议兼容 `GeneraCarControlApp` 的 `{dp,value}` JSON。

## 功能

| 能力 | 说明 |
|------|------|
| SoftAP | SSID：`Mecanum-Robot-XXXXXX`（开放网络；`XXXXXX` 为 SoftAP MAC 后 3 字节） |
| 十方向遥控 | 前进 / 后退 / 左移 / 右移 / 四斜向 / 顺时针 / 逆时针（高低电平全速） |
| 失联停车 | 方向指令超过约 400 ms 未刷新则自动停车 |
| 摄像头云台 | **GPIO38** 水平舵机；滑块 + 快捷角按钮 **左 0° / 中 90° / 右 180°**，上电默认 90° |
| 摄像头 | USB UVC MJPEG 实时预览（`GET /stream`，异步推流，不阻塞遥控）；**上电自动拉高 GPIO40 给摄像头供电**；网页仍可关闭断电，避免发烫 |
| 双通道协议 | HTTP `POST /api/command`（主）+ WebSocket `ws://IP/ws`（辅） |

## 快速开始

```bash
get_idf_v6.1
cd /path/to/esp32-s3-ai-dev-board-mecanum-robot-idf
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

不想编译时可直接烧根目录合并固件 `esp32-s3-ai-dev-board-mecanum-robot-idf.bin`（地址 `0x0`）。

1. 外接 **6–15V** 锂电池（推荐 2 节串联，最多 3 节）；USB **只烧录**，不给电机 / 舵机 / 5V 供电。  
2. 手机/电脑连接 Wi-Fi：`Mecanum-Robot-XXXXXX`（无密码）。  
3. 浏览器打开：http://192.168.4.1/  
4. 上电后固件已拉高 **GPIO40** 给摄像头供电，打开网页即可看到预览。**不用时请点「关闭摄像头」** 拉低 GPIO40，避免发烫。

> 控制台走 UART（USB-Serial-JTAG 已关闭，以便 GPIO19/20 作 USB OTG Host）。

## 硬件引脚

### 电机布局（俯视，车头朝上）

```text
        前
  M1(FL)    M2(FR)
  M3(BL)    M4(BR)
        后
```

| 电机 | 位置 | IN1 | IN2 | 默认 invert |
|------|------|-----|-----|-------------|
| M1 | 左前 FL | GPIO13 | GPIO14 | true |
| M2 | 右前 FR | GPIO21 | GPIO47 | false |
| M3 | 左后 BL | GPIO48 | GPIO1 | true |
| M4 | 右后 BR | GPIO2 | GPIO17 | false |

驱动为 L9110S 高低电平：`IN1=HIGH IN2=LOW` 正转，`IN1=LOW IN2=HIGH` 反转，双低停车。业务层统一「正 = 车体前进」；**左侧轮**（FL / BL）默认 `invert`，可在 `board_pins.hpp` 调整。

### 摄像头云台（舵机）

| 信号 | GPIO |
|------|------|
| 云台水平舵机 | **38**（扩展口通道 7） |

MCPWM 50 Hz，脉宽 500–2500 µs ↔ 0–180°。网页逻辑 **0°=左、180°=右**（固件 `kServoInvert=true` 会映射到硬件）；「摄像头云台」在运动控制上方，含滑块与 **左 0° / 中 90° / 右 180°** 三键。扩展口信号 3.3V；**5V 需外接动力电**。

### USB 摄像头

| 信号 | GPIO |
|------|------|
| D− (DM) | 19 |
| D+ (DP) | 20 |
| 电源开关（MOS 管） | **40** |

摄像头 5V 由 **GPIO40** 经 MOS 管开关：**拉高才供电，拉低断电**。本固件**上电即拉高 GPIO40** 给摄像头供电。网页点「关闭摄像头」拉低断电；需要预览时再点「打开摄像头」。**不用摄像头时请关闭，拉低 GPIO40，防止发烫。**

端子 **MX1.25**，线序：`5V · D− · D+ · GND`。需 Full-Speed 兼容的 UVC（MJPEG）摄像头。

## 模块结构

```text
main/
  app_main.cpp       启动入口
  board_pins.hpp     引脚 / SoftAP / 看门狗（唯一硬件真相）
  motor_driver.*     四路 L9110S 高低电平 + invert
  mecanum_drive.*    十方向运动学 + 失联看门狗
  servo_driver.*     GPIO38 单路舵机（MCPWM）
  usb_camera.*       USB Host + UVC 拉流
  wifi_ap.*          SoftAP
  web_server.*       HTTP API + WebSocket + MJPEG
  web_ui.hpp         遥控网页（方向盘 + 舵机 + 摄像头）
```

## 控制协议

```json
{"dp":"direction","value":"forward"}
{"dp":"servo","value":90}
```

### 方向 `value`

| value | 含义 |
|-------|------|
| `forward` / `backward` | 前进 / 后退 |
| `left` / `right` | 左平移 / 右平移 |
| `forwardLeft` / `forwardRight` | 左前 / 右前斜移 |
| `backwardLeft` / `backwardRight` | 左后 / 右后斜移 |
| `clockwise` / `counterclockwise` | 原地顺 / 逆时针 |
| `stop` | 停车 |

### HTTP / WebSocket

| 方法 | 路径 | 说明 |
|------|------|------|
| GET | `/` | 控制网页 |
| GET | `/api/status` | `{ssid,direction,servo,camera_powered,camera_connected,...}` |
| POST | `/api/command` | Body 为上述 JSON |
| POST | `/api/camera` | `{"on":true\|false}`：拉高 / 拉低 GPIO40（MOS 管给摄像头 5V）。上电默认已拉高 |
| GET | `/ws` | WebSocket，帧内容同 JSON |
| GET | `/stream` | MJPEG 流 |

## 供电注意

- USB 只能烧录 / 调试，不给电机、舵机、板载 5V 供电。  
- 电机 / 舵机要动，必须外接 **6–15V** 锂电池；**勿反接**。  
- 方向反了：对调电机线，或改 `board_pins.hpp` 中对应 `kMotor*Invert`。

## 依赖

- ESP-IDF **v6.1**（推荐；与仓库其它例程一致）
- Component Manager：`espressif/usb_host_uvc`、`espressif/cjson`
- 目标芯片：ESP32-S3 **N16R8**（16MB Flash + 8MB Octal PSRAM）
