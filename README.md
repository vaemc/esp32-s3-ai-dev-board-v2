# ESP32-S3 AI 开发板 · 官方例程合集

本仓库面向 **ESP32-S3 AI 开发板**（建议规格：ESP32-S3 **N16R8**，16MB Flash + 8MB Octal PSRAM），提供可直接烧录的 ESP-IDF 示例，覆盖板载外设从「点亮验证」到「语音对话」的完整路径。

根目录主要包含：

| 内容 | 路径 | 作用 |
|------|------|------|
| 综合硬件自检 | [`esp32-s3-ai-dev-board-test-idf`](esp32-s3-ai-dev-board-test-idf/) | SoftAP 网页调试台：电机 / 舵机 / USB 摄像头 / WS2812B 灯珠 / 音频；BOOT0 按住录音 / 松开播放；网页播放按钮会播出「欢迎使用ESP32 AI开发板」 |
| 麦克纳姆轮遥控 | [`esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf`](esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf/) | SoftAP 网页：十方向麦克纳姆运动、GPIO38 舵机、USB 摄像头预览 |
| 小智 AI 语音助手 | [`esp32-s3-ai-dev-board-xiaozhi-esp32-idf`](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/) | 离线唤醒、大模型对话、看图问答 |
| 小智 + ST7789 语音控电机 / 舵机 | [`esp32-s3-ai-dev-board-xiaozhi-st7789-idf`](esp32-s3-ai-dev-board-xiaozhi-st7789-idf/) | ST7789 240×240 屏，语音控制第 1 路电机和 GPIO38 舵机 |
| 预编译固件（test） | [`esp32-s3-ai-dev-board-test-idf/...test-idf.bin`](esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin) | 合并包，可直接烧录做开箱自检 |
| 预编译固件（mecanum） | [`...mecanum-robot-idf.bin`](esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf/esp32-s3-ai-dev-board-mecanum-robot-idf.bin) | 合并包，可直接烧录遥控小车 |
| 预编译固件（xiaozhi） | [`esp32-s3-ai-dev-board-xiaozhi-esp32-idf/...xiaozhi....bin`](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin) | 合并包，可直接烧录体验语音助手 |
| 预编译固件（xiaozhi-st7789） | [`esp32-s3-ai-dev-board-xiaozhi-st7789-idf/...st7789-idf.bin`](esp32-s3-ai-dev-board-xiaozhi-st7789-idf/esp32-s3-ai-dev-board-xiaozhi-st7789-idf.bin) | 合并包，带屏语音控电机 / 舵机 |

板子能力与各例程关系可以理解为：

```text
手机 / 电脑（浏览器或小智配网）
        │  Wi-Fi（SoftAP 或 STA）
        ▼
ESP32-S3 AI 开发板固件（按用途选一个）
        │
        ├── 四路电机（L9110S 一类双脚驱动 / 麦克纳姆运动学）
        ├── 七路扩展 IO（舵机 / 传感器 / 显示）
        ├── WS2812B 灯珠 ×2（GPIO39）
        ├── 麦克风 + NS4168 扬声器
        └── USB OTG 摄像头（GPIO19/20，5V 由 GPIO40 MOS 管开关）
```

| 能力 | 说明 |
|------|------|
| USB 摄像头 | USB OTG Host + UVC（MJPEG），GPIO19/20；**5V 由 GPIO40 MOS 管开关**（拉高才供电）；不用时拉低 GPIO40，避免发烫；端子 **MX1.25**，线序 `5V · D− · D+ · GND` |
| 麦克风 | 独立 I2S 采集；`test-idf` 可录音回放，`xiaozhi` 可做语音唤醒与对话 |
| 扬声器 | NS4168 I2S 功放；`test-idf` 网页点「播放测试音」会播出「欢迎使用ESP32 AI开发板」，也可回放录音；`xiaozhi` 可播 TTS；外接端子 **MX1.25** |
| 四路电机 | 双脚控制（高低电平或 PWM）；`mecanum-robot` 提供十方向麦克纳姆遥控 |
| 七路扩展 IO | 可接 **7 路舵机**，或改接 LCD / OLED、温湿度等传感器与模块；`mecanum-robot` 默认用 **GPIO38** |
| WS2812B 灯珠 | 板载 **2 颗**，GPIO39 单线串接（RMT）；`test-idf` 网页「灯珠」Tab 可独立调色 / 模式 / 亮度 |

> **建议：** 先烧 `test-idf` 确认电机 / 舵机 / 摄像头 / 灯珠 / 麦克风扬声器正常；要跑车用 `mecanum-robot`；要语音对话用小智例程。  
> **供电：** USB **只能烧录 / 调试**，**不给电机、舵机、板载 5V 外设供电**；要让电机 / 舵机转动，必须外接 **6–15V** 锂电池（见下文「供电与接线」）。

---

## 供电与接线（务必先读）

### 电压与电池

| 项目 | 要求 |
|------|------|
| 外接电源范围 | **6–15V**（不得超过 15V） |
| 推荐方案 | **2 节锂电池串联**（约 7.4V）即可驱动电机 / 舵机 |
| 最多支持 | **3 节锂电池串联**（约 11.1V，仍须 ≤ 15V） |
| 正负极 | **严禁接反**，接反可能烧毁板子 |

### USB 口说明（只烧录，不给电机 / 5V）

- 板载 **USB 口仅用于烧录程序与串口调试**（给 ESP32-S3 最小系统供电）。  
- **USB 不给电机供电，也不给舵机 / 扩展口所需的 5V 供电。**  
- 只插 USB 时：可以烧录、跑程序；但 **电机不会转、舵机一般不动**（缺外接动力电与有效 5V）。  
- 测电机、测舵机、接大电流负载前，必须先接好 **6–15V 外接锂电池**。

使用注意：

1. 上电前核对外接电源 **+ / −**，接反会烧毁板子。  
2. 外接电源 **6–15V**；推荐 2 节串联，最多 3 节串联。  
3. 电机 / 舵机堵转、短路电流很大，请用带保护电池或加装保险丝。  
4. 仅烧录调试可用 USB；跑车、测电机、接舵机前必须接外电。

---

## 推荐上手路径（最少步骤）

### 你只想马上验证硬件

1. 确认板型为 **ESP32-S3 N16R8**。  
2. **外接 6–15V 锂电池**（推荐 **2 节串联**，最多 3 节）；USB **只用于烧录**，不能给电机 / 舵机 / 5V 供电。  
3. **直接烧录** [`esp32-s3-ai-dev-board-test-idf.bin`](esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin)（见下文「预编译固件」），无需先编译。  
4. 手机/电脑连接开放热点 **`ESP32-S3-AI-Board-XXXXXX`**（无密码；`XXXXXX` 为 SoftAP MAC 后 3 字节）。  
5. 浏览器打开 `http://192.168.4.1/`，用五个 Tab 测电机、舵机、摄像头、灯珠、音频。摄像头 Tab 要点 **「打开摄像头」**（拉高 GPIO40）才会供电；不用时请关闭，拉低 GPIO40，避免发烫。  
6. 「音频」Tab 点 **「播放测试音」**，扬声器会播放「欢迎使用ESP32 AI开发板」；也可 **按住 BOOT0（IO0）录音，松开播放**，确认麦克风 / 扬声器正常。  
7. **串口监控请走 UART**（摄像头占用 OTG 时不要用 USB-JTAG）。

### 你想遥控麦克纳姆轮小车

1. **外接 6–15V 锂电池**（推荐 2 节串联）；USB 只烧录。  
2. 烧录 [`esp32-s3-ai-dev-board-mecanum-robot-idf.bin`](esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf/esp32-s3-ai-dev-board-mecanum-robot-idf.bin)，或进入该目录用 `get_idf_v6.1` + `idf.py build flash`。  
3. 连接热点 **`Mecanum-Robot-XXXXXX`**，浏览器打开 `http://192.168.4.1/`。  
4. 十方向遥控；云台用 GPIO38 滑块或 **左 0° / 中 90° / 右 180°** 快捷角。本固件**上电已拉高 GPIO40** 给摄像头供电，打开网页即可预览；不用时请关闭以免发烫。  
5. 细节见子目录 [`README.md`](esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf/README.md)。

### 你想做 AI 语音助手 / 看图问答

1. 烧录 [`esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin`](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin)，或按源码用 `scripts/build.py` 编译。  
2. 按小智流程配网、绑定；烧录与日志走 **UART**。  
3. **若板子已接好 USB 摄像头**：唤醒小智后可直接问她「**你看到了什么**」，她会拍照并描述画面。摄像头 5V 由 GPIO40 MOS 管控制，该固件启动时会拉高 GPIO40。  
4. 体验唤醒、对话。该固件 MCP 已接 **音量** 与 **`self.camera.take_photo`**。要带 **ST7789 240×240** 屏，并用语音控制电机 / 舵机，改用下一节的 `xiaozhi-st7789-idf`（须先接好 **6–15V 外接锂电池**）。

### 你想二次开发

1. 按官方文档安装 ESP-IDF v6.1：  
   https://docs.espressif.com/projects/esp-idf/zh_CN/release-v6.1/esp32/get-started/index.html  
2. 改硬件自检 / HTTP API → `esp32-s3-ai-dev-board-test-idf`  
3. 改麦克纳姆遥控 / 协议 → `esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf`  
4. 改板级适配 / 语音能力 → `esp32-s3-ai-dev-board-xiaozhi-esp32-idf/main/boards/esp32-s3-ai-dev-board/`  
5. 改带屏语音控电机 / 舵机 → `esp32-s3-ai-dev-board-xiaozhi-st7789-idf/main/boards/esp32-s3-ai-dev-board/`

---

## 烧录与调试口说明（务必先读）

本板涉及 **两套 USB 相关路径**，容易踩坑：

| 用途 | 怎么接 | 说明 |
|------|--------|------|
| 烧录 / 串口日志 | **UART**（板载 USB-Serial 或外接 USB-TTL） | **仅烧录与调试**；不给电机 / 5V |
| USB 摄像头 | 板载 **USB OTG**（GPIO19 DM / GPIO20 DP）；5V 由 **GPIO40 MOS 管**开关 | 启用 Host 后 **不要** 再用 USB-JTAG 当控制台 |

要点：

1. 涉及摄像头的固件（`test-idf`、`mecanum-robot`、`xiaozhi`）会关闭 USB-Serial-JTAG，把 GPIO19/20 留给 OTG Host。  
2. 芯片目标一律按 **`esp32s3`**；Flash / PSRAM 按 N16R8（16MB + 8MB Octal）理解。  
3. **电机 / 舵机必须外接 6–15V 锂电池**（推荐 2 节串联，最多 3 节）；USB 不能代替动力电。  
4. 堵转与短路电流很大，请用带保护电源，并注意极性。

### ESP32-S3 无法烧录完整排查

若 Upload 失败、一直 Connecting / Timed out，按下面顺序排查：

1. **降低烧录波特率**  
   高波特率易不稳定。可把 `921600` 降到 **`460800` / `115200`** 后重试。  
2. **核对选择正确串口**  
   确认选中的是本板 **UART 对应 COM / tty**，不要选成摄像头 OTG 口。  
3. **更换 USB 2.0 接口烧录**  
   尽量用电脑 **原生 USB 2.0** 口；USB 3.0 更容易出现供电干扰、烧录中断。  
4. **数据线与供电**  
   使用可传数据的线（不要只能充电的线）；必要时换线 / 换口再试。

---

## 预编译固件（可直接烧录）

不想搭 ESP-IDF 环境时，可直接烧录仓库里已经打包好的合并固件（含 bootloader / 分区表 / app，从地址 **`0x0`** 整片写入）：

| 示例 | 固件文件 | 大小约 |
|------|----------|--------|
| 综合硬件测试 | [`esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin`](esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin) | ~1.1 MB |
| 麦克纳姆轮遥控 | [`esp32-s3-ai-dev-board-mecanum-robot/.../esp32-s3-ai-dev-board-mecanum-robot-idf.bin`](esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf/esp32-s3-ai-dev-board-mecanum-robot-idf.bin) | ~1.1 MB |
| 小智 AI 语音助手 | [`esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin`](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin) | ~8.6 MB |
| 小智 + ST7789 | [`esp32-s3-ai-dev-board-xiaozhi-st7789-idf/esp32-s3-ai-dev-board-xiaozhi-st7789-idf.bin`](esp32-s3-ai-dev-board-xiaozhi-st7789-idf/esp32-s3-ai-dev-board-xiaozhi-st7789-idf.bin) | ~8.7 MB |

### 命令行烧录（esptool）

把 `PORT` 换成实际串口（如 `/dev/ttyUSB0`、`COM3`）：

```bash
# 综合硬件测试
esptool.py --chip esp32s3 -p PORT -b 921600 write_flash 0x0 \
  esp32-s3-ai-dev-board-test-idf/esp32-s3-ai-dev-board-test-idf.bin

# 麦克纳姆轮遥控
esptool.py --chip esp32s3 -p PORT -b 921600 write_flash 0x0 \
  esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf/esp32-s3-ai-dev-board-mecanum-robot-idf.bin

# 小智 AI
esptool.py --chip esp32s3 -p PORT -b 921600 write_flash 0x0 \
  esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin

# 小智 + ST7789（含 0x800000 资源分区）
esptool.py --chip esp32s3 -p PORT -b 921600 write_flash 0x0 \
  esp32-s3-ai-dev-board-xiaozhi-st7789-idf/esp32-s3-ai-dev-board-xiaozhi-st7789-idf.bin
```

### 图形工具

也可用乐鑫 **Flash Download Tool**：

1. 芯片选 **ESP32-S3**  
2. 勾选 SPI FLASH，路径选对应 `.bin`  
3. 地址填 **`0x0`**  
4. 选择正确 COM 口后开始

烧录完成后的使用方式与下文各示例「快速开始」一致。

---

## 示例怎么选

| 示例 | 定位 | 适合谁 | 主要用到的外设 |
|------|------|--------|----------------|
| [test-idf](#1-综合硬件测试--esp32-s3-ai-dev-board-test-idf) | 开箱自检 / 外设调试台 | 刚拿到板子、对接硬件、排查接线 | 四路电机、七路扩展 IO、USB 摄像头、WS2812B 灯珠、麦克风 / 扬声器（BOOT0 录音回放；网页播放「欢迎使用ESP32 AI开发板」） |
| [mecanum-robot-idf](#2-麦克纳姆轮遥控--esp32-s3-ai-dev-board-mecanum-robot-idf) | SoftAP 网页十方向遥控小车 | 接好麦克纳姆轮与云台，马上开跑 | 四路电机、GPIO38 舵机、USB 摄像头 |
| [xiaozhi-esp32-idf](#3-小智-ai-语音助手--esp32-s3-ai-dev-board-xiaozhi-esp32-idf) | 离线唤醒 + 大模型语音对话 | 做 AI 语音入口、看图问答 | 麦克风、扬声器、USB 摄像头 |
| [xiaozhi-st7789-idf](#4-小智带屏语音控电机--舵机--esp32-s3-ai-dev-board-xiaozhi-st7789-idf) | ST7789 240×240 + 语音控电机 / 舵机 | 要屏幕，并用嘴控制第 1 路电机和 GPIO38 舵机 | 屏幕、麦克风、扬声器、M1 电机、GPIO38 舵机、USB 摄像头 |

---

## 1. 综合硬件测试 · `esp32-s3-ai-dev-board-test-idf`

### 是做什么的

把开发板当成「带网页的调试台」。板子开 SoftAP，手机/电脑连上后打开浏览器，用五个 Tab 分别测电机、舵机、USB 摄像头、WS2812B 灯珠、音频；另外可用 **BOOT0（IO0）** 按住录音、松开播放，验证麦克风与扬声器，无需改代码就能验证硬件是否工作。

能做什么：

- **四路电机**：高低电平正反转，或 PWM 单独调速（两种模式分开，避免混用）
- **七路扩展 IO**：固件默认按舵机测 0°–180°、一键回中；硬件上也可改接 LCD / OLED、温湿度等传感器（需自行改固件）
- **USB UVC 摄像头**：网页「摄像头」Tab 点 **「打开摄像头」**（拉高 GPIO40）即可预览。**不用时请关闭**，拉低 GPIO40 断电，避免发烫
- **WS2812B 灯珠**：板载 2 颗（GPIO39），网页里可独立选灯、调颜色 / 模式 / 亮度 / 速度
- **麦克风 / 扬声器**：按住 **BOOT0（IO0，板载上拉）** 录音，松开播放（最长约 8s，16 kHz mono；I2S 与 xiaozhi 一致）。网页「音频」Tab 点 **「播放测试音」** 会播放：「欢迎使用ESP32 AI开发板」

更细的引脚、HTTP API、源码结构见 [`esp32-s3-ai-dev-board-test-idf/README.md`](esp32-s3-ai-dev-board-test-idf/README.md)。  
电机、扩展脚与音频脚见下文「硬件引脚速查」。

### 适用人群

- 第一次给这块板烧程序的人
- 需要排查电机 / 舵机 / 摄像头 / 灯珠 / 麦克风扬声器接线的人
- 做二次开发前想先确认硬件正常的人

### 环境准备

| 项目 | 说明 |
|------|------|
| 芯片 | ESP32-S3，推荐 **N16R8** |
| 工具链 | 直接烧预编译包 **或** ESP-IDF（推荐 **v6.1**） |
| 组件 | `espressif/usb_host_uvc`（源码编译时由 Component Manager 拉取） |
| 串口 | **UART** 烧录与监控 |
| 供电 | 测电机 / 舵机前须外接 **6–15V** 锂电池；USB 只烧录 |

### 快速开始

**方式 A · 直接烧预编译包**（无需编译）：见上文 [预编译固件](#预编译固件可直接烧录)。

**方式 B · 源码编译：**

```bash
cd esp32-s3-ai-dev-board-test-idf
idf.py set-target esp32s3
idf.py build flash monitor
```

### 烧录成功后怎么验证

1. 已外接 **6–15V** 锂电池（推荐 2 节串联）；仅 USB 时电机 / 舵机不会动。  
2. 手机 Wi-Fi 列表中出现 **`ESP32-S3-AI-Board-XXXXXX`**（开放网络）。  
3. 连接该热点；若提示「无互联网」，选择 **仍要连接**。  
4. 浏览器打开 `http://192.168.4.1/`。  
5. 「电机」Tab：按正转 / 反转 / 停止，再试 PWM。  
6. 「舵机」Tab：拖动角度、一键回中。  
7. 「摄像头」Tab：点 **「打开摄像头」**（GPIO40 拉高）应有 MJPEG 预览。**不用时请点「关闭摄像头」** 拉低 GPIO40，避免发烫。  
8. 「灯珠」Tab：两颗 WS2812B 应能独立变色；上电默认灯珠 1 蓝色、灯珠 2 绿色。  
9. 「音频」Tab：点 **「播放测试音」**，扬声器应播放「欢迎使用ESP32 AI开发板」。  
10. **按住 BOOT0（IO0）对着板子说话，松开后扬声器应回放刚录的声音**（最长约 8s）。

---

## 2. 麦克纳姆轮遥控 · `esp32-s3-ai-dev-board-mecanum-robot-idf`

### 是做什么的

把开发板变成 **SoftAP 遥控小车**。手机连上热点后打开网页，可做十方向麦克纳姆运动、GPIO38 摄像头云台，以及 USB UVC 实时预览。控制协议兼容 `GeneraCarControlApp` 的 `{dp,value}` JSON。

能做什么：

- **十方向遥控**：前进 / 后退 / 左右平移 / 四斜向 / 原地顺逆时针；约 400 ms 无指令自动停车  
- **摄像头云台**：GPIO38 水平舵机；滑块 + **左 0° / 中 90° / 右 180°**  
- **USB UVC 摄像头**：页面顶部 MJPEG 预览（异步推流，不阻塞遥控）；**上电自动拉高 GPIO40** 供电，打开网页即可预览；不用时请关闭以免发烫

更细的引脚、协议与源码结构见：

- [`esp32-s3-ai-dev-board-mecanum-robot/README.md`](esp32-s3-ai-dev-board-mecanum-robot/README.md)
- [`mecanum-robot-idf/README.md`](esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf/README.md)

### 适用人群

- 已接好麦克纳姆轮与 GPIO38 舵机、想马上开跑的人
- 需要兼容 App / 网页 `{dp,value}` 遥控协议的人

### 环境准备

| 项目 | 说明 |
|------|------|
| 芯片 | ESP32-S3，推荐 **N16R8** |
| 工具链 | 直接烧预编译包 **或** ESP-IDF **v6.1** |
| 组件 | `espressif/usb_host_uvc`、`espressif/cjson` |
| 串口 | **UART** 烧录与监控 |
| 供电 | 跑车 / 转舵机前须外接 **6–15V** 锂电池；USB 只烧录 |

### 快速开始

**方式 A · 直接烧预编译包**（无需编译）：见上文 [预编译固件](#预编译固件可直接烧录)。

**方式 B · 源码编译：**

```bash
get_idf_v6.1
cd esp32-s3-ai-dev-board-mecanum-robot/esp32-s3-ai-dev-board-mecanum-robot-idf
idf.py set-target esp32s3
idf.py build flash monitor
```

### 烧录成功后怎么验证

1. 已外接 **6–15V** 锂电池；仅 USB 时电机 / 舵机不会动。  
2. 连接开放热点 **`Mecanum-Robot-XXXXXX`**，打开 `http://192.168.4.1/`。  
3. 十方向遥控应能平移 / 斜移 / 原地转；松手后约 400 ms 内停车。  
4. 云台滑块与三个快捷角按钮可转到对应角度；上电已拉高 GPIO40，顶部应有预览。不用时请关闭，避免发烫。

---

## 3. 小智 AI 语音助手 · `esp32-s3-ai-dev-board-xiaozhi-esp32-idf`

### 是做什么的

把开发板变成 **语音交互入口**。基于开源 [小智 XiaoZhi](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/README_zh.md) 固件，已适配本板的麦克风、扬声器和 USB 摄像头：支持离线唤醒、大模型语音对话，并可通过 MCP 调用 `self.camera.take_photo` 看图问答。

能做什么：

- 麦克风采集 + 扬声器播报（simplex I2S）
- 离线语音唤醒、WebSocket / MQTT+UDP 云端对话
- USB UVC 摄像头拍照，供 AI「看见」周围环境
- 设备端 MCP：本目录固件已接 **音量** 与 **`self.camera.take_photo`**。语音控制电机 / 舵机在 [`xiaozhi-st7789-idf`](#4-小智带屏语音控电机--舵机--esp32-s3-ai-dev-board-xiaozhi-st7789-idf)

本仓库中的板级适配目录：

`main/boards/esp32-s3-ai-dev-board/`

更细说明见：

- [`boards/esp32-s3-ai-dev-board/README.md`](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/main/boards/esp32-s3-ai-dev-board/README.md)
- [`README_zh.md`](esp32-s3-ai-dev-board-xiaozhi-esp32-idf/README_zh.md)

### 适用人群

- 做 AI 语音入口、看图问答的人
- 需要在小智固件上继续扩展本板 MCP 工具的人

### 环境准备

| 项目 | 说明 |
|------|------|
| 芯片 | ESP32-S3 **N16R8** |
| 工具链 | **ESP-IDF ≥ 6.0.1，推荐 v6.1**（不支持 IDF 5.x） |
| 构建入口 | `python3 scripts/build.py esp32-s3-ai-dev-board` |
| 串口 | **UART**；摄像头占用 OTG |

### 快速开始

**方式 A · 直接烧预编译包**（无需编译）：见上文 [预编译固件](#预编译固件可直接烧录)。

**方式 B · 源码编译：**

```bash
cd esp32-s3-ai-dev-board-xiaozhi-esp32-idf
# 先 source 对应 IDF 环境
python3 scripts/build.py esp32-s3-ai-dev-board
idf.py -p /dev/ttyUSB0 flash monitor
```

### 烧录成功后怎么验证

1. 按小智流程完成配网 / 绑定。  
2. 唤醒词触发后能进入对话，扬声器有 TTS。  
3. **已接摄像头时**：对小智说「**你看到了什么**」（或「看一看」），她会拍照并回答画面内容。  
4. 日志与烧录始终走 UART，勿与摄像头口抢同一物理接口。

> 建议 **上电前插好摄像头**，再问「你看到了什么」。需 Full-Speed UVC MJPEG 摄像头（端子 MX1.25，线序 `5V · D− · D+ · GND`）。摄像头 5V 由 **GPIO40 MOS 管**控制，小智固件初始化摄像头时会拉高 GPIO40。

---

## 4. 小智带屏语音控电机 / 舵机 · `esp32-s3-ai-dev-board-xiaozhi-st7789-idf`

### 是做什么的

在小智语音对话上接 **ST7789 240×240** 屏幕，并用设备端 MCP 语音控制 **第 1 路电机** 和 **GPIO38 舵机**。麦克风、扬声器、USB 摄像头与上一节小智固件相同。屏幕上会显示状态（待命 / 聆听中）、彩色表情和对话文字。

板级代码：

`esp32-s3-ai-dev-board-xiaozhi-st7789-idf/main/boards/esp32-s3-ai-dev-board/`

更细说明见 [`boards/esp32-s3-ai-dev-board/README.md`](esp32-s3-ai-dev-board-xiaozhi-st7789-idf/main/boards/esp32-s3-ai-dev-board/README.md)。

### 适用人群

- 要在小智上同时看屏幕、语音对话，并用嘴控制电机和舵机的人

### 环境准备

| 项目 | 说明 |
|------|------|
| 芯片 | ESP32-S3 **N16R8** |
| 屏幕 | ST7789 SPI，分辨率 **240×240** |
| 工具链 | **ESP-IDF ≥ 6.0.1，推荐 v6.1**（`get_idf_v6.1`；不支持 IDF 5.x） |
| 构建入口 | `python3 scripts/build.py esp32-s3-ai-dev-board` |
| 串口 | **UART**；摄像头占用 OTG |
| 供电 | 转电机 / 舵机前须外接 **6–15V** 锂电池；USB 只烧录 |

### 快速开始

不想编译时，直接烧录合并包 [`esp32-s3-ai-dev-board-xiaozhi-st7789-idf.bin`](esp32-s3-ai-dev-board-xiaozhi-st7789-idf/esp32-s3-ai-dev-board-xiaozhi-st7789-idf.bin)（地址 `0x0`，已含资源分区）。

```bash
get_idf_v6.1
cd esp32-s3-ai-dev-board-xiaozhi-st7789-idf
python3 scripts/build.py esp32-s3-ai-dev-board
idf.py -p /dev/ttyUSB0 flash monitor
```

`idf.py flash` 会同时写入应用程序（`0x20000`）和资源分区（`0x800000`，含唤醒词与彩色表情）。只烧应用、不烧资源时，屏幕没有彩色表情，唤醒词也不会加载。

### 屏幕怎么接

用杜邦线把 ST7789 模组接到扩展口。**SCL / SDA / DC** 必须接到 MCU；**RST / CS / BLK** 可以按下面两种接法二选一。舵机信号仍接 **GPIO38**。

**VCC 按屏幕规格选供电。** 很多 ST7789 模组自带 3.3V LDO，**3.3V 和 5V 都能用**；少数模组只标 3.3V，就只接 3.3V。不确定时直接问屏幕卖家，或看屏幕背面有没有 3.3V / 5V 的丝印、贴纸。SCL / SDA / DC 是 ESP32-S3 的 **3.3V 逻辑**，不要接到 5V。VCC / RST / BLK **不要接到 6–15V 电池**。

#### 引脚接法对照

| 屏幕丝印 | 全 GPIO 接法（默认可调背光） | 省 IO 接法 | 说明 |
|----------|------------------------------|------------|------|
| VCC | 板载 **3.3V 或 5V**（看模组） | 同左 | 按屏幕参数选：问卖家，或看背面丝印 / 贴纸。约一半模组 3.3V / 5V 都支持。不要接到 6–15V 电池 |
| GND | 板载 **GND** | 同左 | 与电池负极、舵机负极共地 |
| SCL / SCK | **GPIO4** | **GPIO4** | SPI 时钟，必须接 MCU |
| SDA / MOSI | **GPIO5** | **GPIO5** | SPI 数据，必须接 MCU |
| DC / RS | **GPIO7** | **GPIO7** | 命令 / 数据，必须接 MCU |
| RST / RES | **GPIO6** | **5V** | 低电平复位。接到 5V 等于一直使能，**省 GPIO6** |
| CS | **GPIO15** | **GND** | 低电平片选。接地等于一直选中，**省 GPIO15** |
| BLK / BL / LED | **GPIO16** | **5V** | 全 GPIO 时固件 PWM 调亮度；接到 5V 背光常亮，**省 GPIO16** |

省 IO 接法一共少用 3 个脚（GPIO6 / 15 / 16），代价是语音「调亮度」无效，背光常亮。**这套接法可能需要改代码**：默认固件仍会占用 GPIO6 / 15 / 16 做复位、片选和背光 PWM。要把这三脚空出来给别的外设，或上电不亮 / 花屏时，改 `esp32-s3-ai-dev-board-xiaozhi-st7789-idf/main/boards/esp32-s3-ai-dev-board/config.h`：

| 省 IO 接线 | 可能要改的宏 | 改成 |
|------------|--------------|------|
| RST → 5V | `DISPLAY_SPI_RESET_PIN` | `GPIO_NUM_NC`（改由软件复位） |
| CS → GND | `DISPLAY_SPI_CS_PIN` | `GPIO_NUM_NC`（一直片选，不再驱动 GPIO15） |
| BLK → 5V | `DISPLAY_BACKLIGHT_PIN` | `GPIO_NUM_NC`（不再 PWM GPIO16） |

改完后重新编译烧录。`DISPLAY_BACKLIGHT_PIN` 改成 `GPIO_NUM_NC` 时，还要在同目录 `esp32_s3_ai_dev_board.cc` 里不要再创建 `PwmBacklight`，否则 LEDC 会绑到无效脚。扩展口 **5V 要外接 6–15V 电池才有效**；只插 USB 时若屏不亮，把 VCC / RST / BLK 改接到板载 **3.3V**（模组支持 3.3V 时）。模组规格只写 3.3V 时，VCC / RST / BLK 都接 3.3V，不要接 5V。

全 GPIO 接法示意：

```text
ST7789 240x240                ESP32-S3 AI 开发板
VCC  -----------------------> 3.3V 或 5V（看模组）
GND  -----------------------> GND
SCL  -----------------------> GPIO4
SDA  -----------------------> GPIO5
DC   -----------------------> GPIO7
RST  -----------------------> GPIO6
CS   -----------------------> GPIO15
BLK  -----------------------> GPIO16
```

省 IO 接法示意（CS 接地、RST / BLK 接 5V）：

```text
ST7789 240x240                ESP32-S3 AI 开发板
VCC  -----------------------> 3.3V 或 5V（看模组）
GND  -----------------------> GND
SCL  -----------------------> GPIO4
SDA  -----------------------> GPIO5
DC   -----------------------> GPIO7
RST  -----------------------> 5V          ← 一直使能，省 GPIO6
CS   -----------------------> GND         ← 一直片选，省 GPIO15
BLK  -----------------------> 5V          ← 背光常亮，省 GPIO16
```

固件里的屏参（一般不用改）：

| 项目 | 值 |
|------|----|
| 分辨率 | 240 × 240 |
| SPI | 模式 3，时钟 20 MHz（杜邦线不建议拉到 40 MHz，容易花屏） |
| 颜色 | RGB，开启颜色反转 |
| 显示窗口 | 从第 0 行开始，`DISPLAY_OFFSET_Y = 0` |

上电后背光应亮，屏幕中央是表情，顶部是 Wi-Fi 图标和状态文字（例如「正在初始化...」「待命」），说话后底部出现对话。若出现下面几种情况，先查接线，不要先改分辨率：

| 现象 | 先查什么 |
|------|----------|
| 完全不亮 | VCC 是否按模组接到 3.3V 或 5V、GND 是否共地；全 GPIO 时 BLK 接 GPIO16，省 IO 时 BLK 接 5V（只插 USB 时 5V 可能没电，改接 3.3V 试） |
| 有背光但花屏、竖条 | SCL 与 SDA 是否接反；杜邦线是否过长；时钟保持 20 MHz |
| 画面上下颠倒或左右反 | 模组扫描方向不同。只改这一块板的 `DISPLAY_MIRROR_X` / `DISPLAY_MIRROR_Y`，不要改其它板型的引脚 |
| Wi-Fi 图标跑到屏幕竖向中间、文字被切成点 | `DISPLAY_OFFSET_Y` 被改成了 80。这块屏保持 **0** |
| 只有表情、汉字是乱点或只剩「...」 | 资源分区没烧进去，或字体格式不对。重新烧录，确认地址 `0x800000` 的 `generated_assets.bin` 已写入 |

### 电机和舵机怎么接

语音只控制 **第 1 路电机（左前 M1）** 和 **一路舵机**。电机驱动在板上（L9110S 一类），舵机插在扩展口。

| 外设 | 信号 | 电源 |
|------|------|------|
| 电机 M1 | IN1 = **GPIO13**，IN2 = **GPIO14**（已在板上，不用再飞线） | 电机电源来自 **6–15V** 外接电池，不来自 USB |
| 舵机 | 信号线（通常橙 / 黄）接 **GPIO38** | 红线接扩展口 **5V**，棕 / 黑线接 **GND**。5V 只有接上外接电池后才有效 |

舵机脉宽 50 Hz，500 µs = 0°，1500 µs = 90°，2500 µs = 180°。上电默认停在 **90°**，电机默认两脚都是低电平（停止）。

> 只插 USB、VCC 接到 3.3V 时可以亮屏、配网、对话，但电机不会转，舵机一般也不动；RST / BLK 若接 5V，只插 USB 时这根 5V 可能没电。测 MCP 控制前先接好 **6–15V** 锂电池（推荐 2 节串联，最多 3 节），并核对正负极。

### 设备端 MCP 怎么用

这里的 MCP 是小智的设备端工具：你说完话，云端大模型决定调用哪一个工具，板子再去拉 GPIO 或调 PWM。不需要自己发 JSON。使用顺序：

1. 按上一节接好屏幕；要转电机 / 舵机时接上外接电池。  
2. 烧录本固件，按小智流程配网、绑定。屏幕进入「待命」。  
3. 对麦克风说唤醒词 **「你好小智」**。屏幕状态变为「聆听中...」。  
4. 接着说下表里的口令。听到回复、屏幕底部出现文字后，再看电机或舵机有没有动。  
5. 一轮对话结束后会回到待命，下一次先重新唤醒。

电机和舵机：

| 你说 | 设备端工具 | 板子做什么 |
|------|------------|------------|
| 电机正转 | `self.motor.forward` | GPIO13 高、GPIO14 低，M1 全速正转 |
| 电机反转 | `self.motor.reverse` | GPIO13 低、GPIO14 高，M1 全速反转 |
| 电机停止 / 电机停止转动 / 电机停下 | `self.motor.stop` | GPIO13、GPIO14 都拉低 |
| 舵机转动到 80 度 | `self.servo.set_angle` | GPIO38 转到 80°。把数字换成 0–180 里的任意角度，例如 110 度 |
| 转到 110 度 | `self.servo.set_angle` | 同上，角度参数为 110 |
| 舵机回中 / 舵机回正 | `self.servo.center` | GPIO38 转到 90° |

屏幕、喇叭和摄像头（同一份固件里已有，不用说工具名）：

| 你说 | 设备端工具 | 板子做什么 |
|------|------------|------------|
| 音量调到 50 / 大声一点 | `self.audio_speaker.set_volume` | 扬声器音量 0–100 |
| 屏幕亮度调到 30 / 调亮一点 | `self.screen.set_brightness` | GPIO16 背光 PWM，0–100。BLK 已直接接 5V 时常亮，调了不变 |
| 切换深色主题 / 浅色主题 | `self.screen.set_theme` | 界面改为 `dark` 或 `light` |
| 你看到了什么 | `self.camera.take_photo` | 拍一张 USB 摄像头画面并描述。摄像头要在上电前插好；固件会拉高 GPIO40 给摄像头供电 |

说明：

- 口令是给云端大模型听的，说完整句即可，不必念 `self.motor.forward`。工具描述是中文，方便模型对上「正转 / 反转 / 停止 / 转到 N 度 / 回中」。  
- 电机只有第 1 路。说「四个电机都转」不会带动 M2 / M3 / M4。  
- 舵机角度超出 0–180 时，固件会夹到 0 或 180。  
- 若实物电机转向和「正转」相反，对调该路电机两根输出线，或在板级代码里交换 GPIO13 / GPIO14 的高低电平。不要为了换向去改屏幕引脚。  
- 不带屏幕的 `xiaozhi-esp32-idf` 只有音量和拍照，没有 `self.motor.*` / `self.servo.*`。要语音控电机和舵机，必须烧 **本目录** 的带屏固件。

### 烧录成功后怎么验证

1. 已外接 **6–15V** 锂电池（推荐 2 节串联）。只插 USB 时电机不转、舵机一般不动。  
2. 屏幕点亮，分辨率 240×240：表情在中间，状态文字在顶部，Wi-Fi 图标在左上角。按小智流程配网 / 绑定。  
3. 说「你好小智」，状态变为「聆听中...」。  
4. 说「**电机正转**」「**电机反转**」「**电机停止转动**」，第 1 路电机应跟着转和停。  
5. 说「**舵机转动到 80 度**」「**舵机转动到 110 度**」「**舵机回中**」，GPIO38 舵机应转到对应角度（回中为 90 度）。  
6. 全 GPIO 接法时，说「屏幕亮度调到 20」，背光应明显变暗；再说「调亮一点」应恢复。BLK 已接 5V 的省 IO 接法背光常亮，这一步可跳过。  
7. 已接摄像头时，可以问「你看到了什么」。

---

## 硬件引脚速查（各例共用）

### WS2812B 灯珠

| 项目 | 说明 |
|------|------|
| 数量 | **2 颗**，单线串接 |
| 数据脚 | **GPIO39**（RMT 输出） |
| 供电 | 板载 3.3V / 5V 电路已接好，无需再飞线 |
| 固件 | 仅 `test-idf` 网页「灯珠」Tab 控制；小智 / 麦克纳姆例程默认不驱动这两颗灯 |

上电默认：灯珠 1 蓝色、灯珠 2 绿色。网页可给两颗灯配置不同颜色与模式（常亮 / 呼吸 / 彩虹 / 闪烁等）。

### 电机布局与驱动方式（俯视，车头朝上）

四路电机由板载 **L9110S** 一类双脚驱动（每路 **IN1 / IN2**）。用法与常见麦克纳姆 / 四驱小车一致。

```text
        前
  M1(FL)    M2(FR)
  M3(BL)    M4(BR)
        后
```

| 电机 | 位置 | 别名 | IN1 | IN2 | test-idf |
|------|------|------|-----|-----|----------|
| M1 | 左前 FL | A / Wheel0 | GPIO13 | GPIO14 | ✓ |
| M2 | 右前 FR | B / Wheel1 | GPIO21 | GPIO47 | ✓ |
| M3 | 左后 BL | C / Wheel2 | GPIO48 | GPIO1 | ✓ |
| M4 | 右后 BR | D / Wheel3 | GPIO2 | GPIO17 | ✓ |

说明：

- GPIO1 / GPIO2 与 strapping 相关，电机占用时请保证上电电平符合启动要求。  
- 若实物转向与预期相反：对调该电机两根线，或在固件里改对应轮 `invert` / 极性。  
- 供电要求见上文「[供电与接线](#供电与接线务必先读)」。

### 电机驱动方式（高低电平正反转 / PWM 调速）

每路电机由 L9110S 的两个输入脚 **IN1 / IN2** 控制。硬件支持两种常用写法：

**1. 高低电平驱动正反转（`test-idf` 数字模式 / 按键全速跑车常用）**

用数字高低电平即可控制转向与启停，适合网页按键、全速跑车：

与本仓库 `esp32-s3-ai-dev-board-test-idf` 中 `motor_driver.cpp` 一致的逻辑（业务层「正转 = 车体前进」；个别轮可在固件内做 `invert` 校正）：

| IN1 | IN2 | 电机效果 |
|-----|-----|----------|
| HIGH | LOW | 正转（全速） |
| LOW | HIGH | 反转（全速） |
| LOW | LOW | 停止（本固件停车方式） |
| HIGH | HIGH | 停止 / 刹车（不同批次表现可能略有差异，本固件不用） |

网页（`test-idf`）：**点正转 / 反转 → 对应轮全速；点停止 → 双低停车**。

**2. PWM 调速（`test-idf` 已提供；二次开发也可用）**

保持 **一个引脚为低电平**，对 **另一个引脚输出 PWM**，用占空比控速；换向时把 PWM 换到另一脚，原脚拉低。

本板 `test-idf` 的约定（LEDC 20 kHz，10-bit；与数字模式按钮分开，勿混用）：

| 方向 | 固定为低 | 输出 PWM | 说明 |
|------|----------|----------|------|
| 正转 | IN2 = LOW | IN1 = PWM | 占空比越大越快 |
| 反转 | IN1 = LOW | IN2 = PWM | 占空比越大越快 |
| 停止 | IN1 = LOW | IN2 = LOW | 两端拉低 |

通用写法示意（Arduino 风格；ESP-IDF 下请用 LEDC / `ledc_set_duty`，逻辑相同）：

```cpp
// 正转调速：IN2 拉低，IN1 输出 PWM
digitalWrite(IN2, LOW);
analogWrite(IN1, speed);   // 0~255，越大越快

// 反转调速：IN1 拉低，IN2 输出 PWM
digitalWrite(IN1, LOW);
analogWrite(IN2, speed);

// 停车
digitalWrite(IN1, LOW);
digitalWrite(IN2, LOW);
```

说明：

- 四路可独立全速或各自 PWM；`test-idf` 网页上数字与 PWM 分两组操作。  
- 若实物转向相反：对调该电机两根线，或改对应轮 `invert`。  
- 上表「正转 / 反转」指驱动逻辑；与线序、轮安装方向有关。

### 七路扩展 IO（舵机 / 传感器 / 显示）

七路扩展口可接 **舵机**，也可改接其它外设（需按模块协议自行改固件；`test-idf` 默认按舵机驱动）：

| 通道 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|------|---|---|---|---|---|---|---|
| GPIO | 4 | 5 | 6 | 7 | 15 | 16 | 38 |

典型用途（举例，不限）：

| 类型 | 说明 |
|------|------|
| 舵机 | `test-idf` 默认：MCPWM 50 Hz，500–2500 µs ↔ 0–180°，上电 90°；适合机械臂 / 云台 |
| 显示 | LCD、OLED 等（I2C / SPI 等，按模块接线与驱动改固件） |
| 传感器 | 温湿度、距离、姿态等；GPIO / I2C / 单总线等视模块而定 |
| 其它模块 | 继电器、按键、LED 等通用 IO 扩展 |

要点：

1. **信号电平为 ESP32-S3 3.3V 逻辑**；5V 针只给外设供电，不要把 5V 接到 IO 信号脚。  
2. 扩展口 **5V 依赖外接 6–15V 动力电**；只插 USB 时 5V 无效，舵机 / 多数 5V 模块不会工作（见「供电与接线」）。  
3. 同一组脚不要同时当舵机与其它外设混用；改接后需同步改固件，勿再按舵机网页 Tab 硬控。  
4. 烧录 **带屏小智**（`xiaozhi-st7789-idf`）时，**GPIO4 / 5 / 7** 必须给 ST7789（SCL / SDA / DC）。RST / CS / BLK 默认同 GPIO6 / 15 / 16；也可 RST 接 5V、CS 接地、BLK 接 5V，省掉这 3 个 IO，**可能要改 `config.h` 里对应宏为 `GPIO_NUM_NC`**。对照表见「[屏幕怎么接](#屏幕怎么接)」。舵机信号改接 **GPIO38**，语音口令见「[设备端 MCP 怎么用](#设备端-mcp-怎么用)」。

### 音频 / BOOT0

| 功能 | GPIO |
|------|------|
| BOOT0（录音键） | 0（板载上拉，按下为低） |
| MIC SD / SCK / WS | 18 / 8 / 3 |
| SPK DOUT / BCLK / LRCK | 9 / 10 / 11 |
| NS4168 CTRL | 12（播放时拉高 ≈ 右声道；不播放时必须为低） |

**重点：** 功放不使用（没有在播放声音）时，CTRL 必须为低电平，NS4168 关断；只有播放声音时才把 GPIO12 拉高（约 3.3V，右声道）。该脚有 10k 上拉到 3.3V，悬空会被拉高，空闲时要输出低电平，不能只改成输入。

- **`test-idf`**：按住 BOOT0 录音，松开播放（`audio_loopback.*`，对齐 xiaozhi `NoAudioCodecSimplex`）。网页「音频」Tab 点 **「播放测试音」** 会播放：「欢迎使用ESP32 AI开发板」（内嵌 16 kHz WAV）。  
- **`xiaozhi`**：同一组 I2S 引脚做唤醒与 TTS。  
- 板载 **扬声器** 外接端子为 **MX1.25**。

### USB 摄像头（OTG Host）

| 信号 | GPIO |
|------|------|
| D− (DM) | 19 |
| D+ (DP) | 20 |
| 电源开关（MOS 管） | **40** |

摄像头 5V **不是常供电**：由 **GPIO40** 经 MOS 管开关，**拉高 GPIO40 摄像头才有电，拉低则断电**。**不用摄像头时必须把 GPIO40 拉低断电，防止摄像头发烫。**

| 固件 | 怎么上电 |
|------|----------|
| `test-idf` | 网页「摄像头」Tab 点 **「打开摄像头」** 拉高 GPIO40；「关闭摄像头」或离开该 Tab 拉低断电。不用时请关闭，避免发烫 |
| `mecanum-robot` | **上电自动拉高 GPIO40** 给摄像头供电；网页「关闭摄像头」拉低断电。不用时请关闭，避免发烫 |
| `xiaozhi` / `xiaozhi-st7789` | 初始化摄像头时自动拉高 GPIO40；不用时仍应拉低 GPIO40，避免发烫 |

板载摄像头端子为 **MX1.25**，线序（从供电侧起）：

```text
5V · D− · D+ · GND
```

需 Full-Speed 兼容的 UVC MJPEG 摄像头。启用 Host 后控制台改走 UART。  
烧录 **小智** 固件并接好摄像头后，可问她「**你看到了什么**」，即可体验看图问答。

---

## 环境与依赖

源码编译前请先安装 **ESP-IDF v6.1**，官方安装教程：

[ESP-IDF 编程指南 · 快速入门（release-v6.1）](https://docs.espressif.com/projects/esp-idf/zh_CN/release-v6.1/esp32/get-started/index.html)

| 示例 | 推荐 ESP-IDF | 备注 |
|------|--------------|------|
| test-idf | **v6.1** | Component：`espressif/usb_host_uvc` |
| mecanum-robot-idf | **v6.1** | SoftAP 遥控 + WebSocket / HTTP；Component：`usb_host_uvc` |
| xiaozhi-esp32-idf | **≥ 6.0.1，推荐 6.1** | 不支持 IDF 5.x；用 `scripts/build.py` 选板 |
| xiaozhi-st7789-idf | **≥ 6.0.1，推荐 6.1** | ST7789 240×240；语音 MCP 控制 M1 与 GPIO38 舵机 |

公共约定：

- 目标芯片：`esp32s3`
- 构建产物、`managed_components/`、`sdkconfig` 等本地文件已被根目录 `.gitignore` 忽略；各示例旁命名的发布用 `.bin` 除外，可随仓库分发
- 涉及 USB 摄像头的固件：**日志口用 UART，摄像头口用 OTG**

---

## 完整联调检查清单

按顺序排查：

1. **供电与接线**  
   - 板型 N16R8；烧录 / 日志走 UART；摄像头走 OTG。  
   - 已外接 **6–15V** 锂电池（推荐 **2 节串联**，最多 3 节），极性正确。  
   - USB **只烧录**，不给电机 / 舵机 / 5V；注意短路与堵转。

2. **先跑 test-idf**  
   - 能搜到 `ESP32-S3-AI-Board-XXXXXX`，浏览器能开 `http://192.168.4.1/`。  
   - 电机正反转、舵机摆角、摄像头预览（点「打开摄像头」拉高 GPIO40；不用时关闭防发烫）、灯珠变色均正常。  
   - 「音频」Tab 点「播放测试音」能听到「欢迎使用ESP32 AI开发板」；按住 BOOT0 录音、松开能听到回放。

3. **再跑 mecanum-robot**  
   - 能搜到 `Mecanum-Robot-XXXXXX`；十方向遥控与失联停车正常。  
   - GPIO38 云台滑块 / 左 0° · 中 90° · 右 180° 可用；上电已给摄像头供电，顶部预览正常。不用时关闭防发烫。

4. **xiaozhi**  
   - IDF ≥ 6.0.1；配网成功；唤醒与 TTS 正常。  
   - 上电前已插好 UVC 摄像头；固件已拉高 GPIO40 供电；可问「你看到了什么」。

5. **xiaozhi-st7789**  
   - 屏幕为 ST7789 240×240。  
   - 外接 6–15V 后，语音能正转 / 反转 / 停止第 1 路电机，并能把 GPIO38 舵机转到指定角度或回中 90°。

6. **方向反了**  
   - 对调电机线，或改固件中对应轮 `invert` / 映射。

---

## 目录速查

```text
esp32-s3-ai-dev-board/
├── README.md                                          ← 本文件（总览与使用引导）
├── README.pdf                                         ← 本说明的 PDF 版本（便于打印 / 离线阅读）
├── scripts/gen_readme_pdf.py                          ← README → PDF
├── esp32-s3-ai-dev-board-test-idf/                    ← 综合硬件自检
│   ├── README.md / README.pdf
│   ├── esp32-s3-ai-dev-board-test-idf.bin             ← 预编译合并固件
│   └── main/                                          ← 电机 / 扩展 IO / 摄像头 / WS2812B / 音频 Tab（播放「欢迎使用ESP32 AI开发板」）/ BOOT0 录音回放 / SoftAP 网页
├── esp32-s3-ai-dev-board-mecanum-robot/
│   ├── README.md / README.pdf                         ← 本目录索引
│   └── esp32-s3-ai-dev-board-mecanum-robot-idf/       ← 麦克纳姆轮遥控
│       ├── README.md / README.pdf
│       ├── esp32-s3-ai-dev-board-mecanum-robot-idf.bin
│       └── main/                                      ← 运动学 / GPIO38 舵机 / 摄像头 / SoftAP 网页
├── esp32-s3-ai-dev-board-xiaozhi-esp32-idf/           ← 小智 AI 语音助手
│   ├── README.md / README_zh.md                       ← 上游小智说明（无单独 PDF）
│   ├── esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin    ← 预编译合并固件
│   ├── scripts/build.py
│   └── main/boards/esp32-s3-ai-dev-board/             ← 本板引脚与摄像头适配
└── esp32-s3-ai-dev-board-xiaozhi-st7789-idf/          ← 小智 + ST7789 240×240 + 语音控电机 / 舵机
    ├── esp32-s3-ai-dev-board-xiaozhi-st7789-idf.bin  ← 预编译合并固件
    ├── scripts/build.py
    └── main/boards/esp32-s3-ai-dev-board/             ← ST7789、M1（GPIO13/14）、舵机 GPIO38
```

---

## 常见问题

**Q：烧录成功但串口没日志 / 乱码？**  
A：涉及摄像头的固件已关闭 USB-JTAG。请改用 **UART** 口，波特率按工程设置（常见 115200）。

**Q：手机连上热点后提示没有网络？**  
A：正常。SoftAP 一般不上网。选择「仍要连接 / 保持连接」，再打开 `http://192.168.4.1/`。

**Q：摄像头 Tab / 遥控页没画面？**  
A：先确认 **GPIO40 已拉高**。摄像头 5V 由 MOS 管控制，GPIO40 为低时没有电。`test-idf` 要点「打开摄像头」；`mecanum-robot` 上电已自动拉高 GPIO40；小智固件会在启动摄像头时自动拉高。若 `mecanum-robot` 网页点过「关闭摄像头」，需再点「打开摄像头」。再确认是 Full-Speed UVC **MJPEG** 摄像头；端子为 **MX1.25**，线序 **`5V · D− · D+ · GND`**。不用摄像头时请拉低 GPIO40，避免发烫。

**Q：麦克纳姆方向反了 / 斜走不对？**  
A：对调对应电机两根线，或改 `board_pins.hpp` 里的 `kMotor*Invert`；运动学见 `mecanum_drive.cpp`。

**Q：按住 BOOT0 没声音 / 录不到？**  
A：确认烧的是带 `audio_loopback` 的 `test-idf`；BOOT0 为 **IO0**（按下为低）；扬声器端子 **MX1.25** 已接好；说话时对着板载麦克风，松开后才播放。最长约 8s。也可先到网页「音频」Tab 点 **「播放测试音」**，应听到「欢迎使用ESP32 AI开发板」，用来先确认喇叭通路。

**Q：网页点播放没声音？**  
A：烧的必须是 `test-idf`。打开 `http://192.168.4.1/` →「音频」Tab → **「播放测试音」**，扬声器应说出「欢迎使用ESP32 AI开发板」。若正在按住 IO0 录音则按钮会失败。喇叭端子 **MX1.25**；GPIO12 仅在播放时拉高。

**Q：电机 / 舵机不动？**  
A：最常见是 **只插了 USB**。请外接 **6–15V** 锂电池后再测；详见「供电与接线」。电机方向反了就对调两根线。

**Q：七路扩展口除了舵机还能接什么？**  
A：可接 LCD / OLED、温湿度等传感器与其它模块；信号 3.3V，5V 需外接动力电。`test-idf` 默认只测舵机，其它外设需自行改固件。

**Q：高低电平与 PWM 能同时用吗？**  
A：不建议混用。`test-idf` 网页已分成两组按钮；PWM 时一脚拉低、另一脚出占空比，见上文真值表。

**Q：烧录一直 Connecting / Timed out？**  
A：降波特率、核对 UART 串口、改用 USB 2.0、换数据线，见上文「无法烧录完整排查」。

**Q：xiaozhi 用 IDF 5.x 能编吗？**  
A：不能。需要 **ESP-IDF ≥ 6.0.1**，推荐 **v6.1**，并用 `scripts/build.py esp32-s3-ai-dev-board`。

**Q：GPIO1 / GPIO2 作电机脚会不会影响启动？**  
A：它们与 strapping 相关。请保证上电电平符合启动要求；若偶发启动异常，优先检查上电时这两脚的外部电路状态。

**Q：灯珠不亮 / 网页没有「灯珠」Tab？**  
A：板载 **2 颗 WS2812B** 在 **GPIO39**，由 `test-idf` 网页「灯珠」Tab 控制。小智、麦克纳姆固件默认不驱动这两颗灯。请确认烧录的是本仓库的 `test-idf` 合并包。

**Q：只想改小智板级引脚去哪改？**  
A：不带电机 MCP 的语音版在 `esp32-s3-ai-dev-board-xiaozhi-esp32-idf/main/boards/esp32-s3-ai-dev-board/`。带 ST7789 和语音控电机 / 舵机的在 `esp32-s3-ai-dev-board-xiaozhi-st7789-idf/main/boards/esp32-s3-ai-dev-board/`。不要直接改其它板型目录来「将就」本板。

**Q：怎么用语音转电机和舵机？**  
A：烧录 `xiaozhi-st7789-idf`，外接 6–15V 电池。唤醒后说「电机正转」「电机反转」「电机停止转动」，或「舵机转动到 80 度」「舵机回中」。电机是第 1 路 GPIO13/14，舵机是 GPIO38。

**Q：ST7789 只能接 3.3V 吗？能少用几个 IO 吗？**  
A：VCC 按屏幕规格选，很多模组 3.3V / 5V 都能用，不要接到 6–15V 电池。不确定就问卖家，或看屏幕背面有没有 3.3V / 5V 参数。SCL / SDA / DC 仍是 3.3V 逻辑。省 IO：CS 接地、RST 接 5V、BLK 接 5V，可空出 GPIO15 / 6 / 16；背光常亮，语音调亮度无效。这套接法**可能要改代码**：把 `config.h` 里 `DISPLAY_SPI_RESET_PIN` / `DISPLAY_SPI_CS_PIN` / `DISPLAY_BACKLIGHT_PIN` 改成 `GPIO_NUM_NC` 后再编译。

---

## 学习路径建议

1. **`test-idf`**：确认电机正反转、舵机摆角、摄像头预览（打开摄像头拉高 GPIO40；不用时关闭防发烫）、灯珠变色、网页播放「欢迎使用ESP32 AI开发板」、BOOT0 录音回放都正常。  
2. **`mecanum-robot-idf`**：接好麦克纳姆轮与 GPIO38 舵机，用网页十方向遥控；上电已给摄像头供电，打开网页即可预览，不用时关闭防发烫。  
3. **`xiaozhi-esp32-idf`**：配网后体验语音唤醒与对话；接上摄像头后问「你看到了什么」做看图问答。  
4. **`xiaozhi-st7789-idf`**：ST7789 240×240 屏；说「电机正转 / 反转 / 停止」控制第 1 路电机，说「舵机转动到 N 度 / 舵机回中」控制 GPIO38。

各子目录 README 含更细的模块划分、HTTP API 与排错说明，开发时以对应目录文档为准。

---

## 许可证与用途

本仓库面向教学、产品演示与二次开发。使用电机与大电流供电时请注意：**外接电压 6–15V**、**推荐 2 节锂电池串联（最多 3 节）**、**正负极不得接反**，并注意短路与过流安全；USB 仅作烧录口。涉及摄像头与语音云端能力时，请遵守当地隐私与平台服务条款。
