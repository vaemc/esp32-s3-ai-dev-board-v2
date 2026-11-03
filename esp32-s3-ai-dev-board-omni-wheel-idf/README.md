# ESP32-S3 三轮全向轮控制台

局域网网页控制的全向轮小车固件：全向移动、原地旋转、浏览器远程喊话。架构为后续摄像头预览预留了清晰扩展点。

控制方向参考 [makermoekoe 全向轮机器人](https://www.youtube.com/watch?v=OIdMkZyhx7E) 的 120° 三轮逆解思路。

## 架构

```
┌─────────────────────────────────────────────────────────┐
│                     Browser (LAN)                       │
│  Joystick / Rotate / Shout UI  +  Camera slot (future)  │
└───────────────┬───────────────────────────┬─────────────┘
                │ HTTP JSON / PCM           │ future MJPEG
                ▼                           ▼
┌─────────────────────────────────────────────────────────┐
│ HttpServer                                              │
│  GET  /                                                 │
│  GET  /api/status                                       │
│  POST /api/drive          {vx,vy,omega|stop}            │
│  POST /api/audio/start|stop                             │
│  POST /api/audio          int16le mono PCM              │
│  (future) GET /api/camera/stream                        │
└───────┬─────────────────────────────┬───────────────────┘
        ▼                             ▼
┌───────────────────┐       ┌───────────────────┐
│ DriveController   │       │ Speaker (I2S TX)  │
│ + failsafe 350ms  │       │ NS4168            │
└─────────┬─────────┘       └───────────────────┘
          ▼
┌───────────────────┐
│ OmniKinematics    │  Twist → 3 wheel speeds
└─────────┬─────────┘
          ▼
┌───────────────────┐
│ MotorDriver PWM   │  L9110S ×3
└───────────────────┘
```

### 模块职责

| 模块 | 文件 | 职责 |
|------|------|------|
| 引脚 | `board_config.hpp` | 电机 / I2S 唯一硬件真相来源 |
| 运动学 | `omni_kinematics.hpp` | `vx,vy,omega` → 三轮速度，饱和归一化 |
| 电机 | `motor_driver.hpp` | L9110S LEDC PWM，死区与刹车停止 |
| 行驶 | `drive_controller.hpp` | 下发扭矩指令 + 断流 failsafe |
| 扬声器 | `speaker.hpp` | I2S 会话式播放，防重入 |
| 网络 | `wifi_sta.hpp` | STA 连接与自动重连 |
| API / UI | `http_server.hpp` `web_page.hpp` | REST + 内嵌响应式控制页 |

### 扩展摄像头

1. 新增 `CameraStreamer` 组件（ESP32-CAM / DVP）。
2. 在 `HttpServer` 注册 `GET /api/camera/stream`（MJPEG）。
3. 网页 `#cameraSlot` 替换为 `<img src="/api/camera/stream">` 或 WebRTC。
4. `/api/status` 的 `camera` 字段改为 `true`。

控制面与媒体面分离，互不阻塞。

## 硬件引脚

### 电机（来自 `esp32-s3-ai-dev-board-idf`，三轮）

| 轮 | IA | IB |
|----|----|----|
| Wheel 0 | GPIO13 | GPIO14 |
| Wheel 1 | GPIO21 | GPIO47 |
| Wheel 2 | GPIO48 | GPIO1 |

`GPIO2 / GPIO38`（原 Motor4）**未使用**。

### 扬声器（来自 xiaozhi `esp32-s3-ai-dev-board`）

| 信号 | GPIO |
|------|------|
| DOUT | 9 |
| BCLK | 10 |
| LRCK/WS | 11 |
| CTRL (NS4168) | 12（拉高 = 右声道） |

音频格式：16 kHz、mono、little-endian int16 PCM。

## API 摘要

```http
POST /api/drive
{"vx":0.2,"vy":0.5,"omega":0}   # -1..1
{"stop":true}

POST /api/audio/start
POST /api/audio          Content-Type: application/octet-stream
POST /api/audio/stop

GET  /api/status
```

行驶指令超过约 350 ms 未刷新会自动停车。

## 编译烧录

```bash
idf.py set-target esp32s3
idf.py build flash monitor
```

Wi-Fi 默认与参考工程相同，见 `wifi_sta.hpp` 中的 SSID / 密码。连接后串口会打印 `http://<ip>/`。

## 网页操作

- 拖动摇杆：平移（前/后/左/右及斜向）
- 按住左转 / 右转：原地旋转，可与平移叠加
- 紧急停止：立即清零
- 开始喊话 / 停止喊话：浏览器麦克风 → 设备扬声器
