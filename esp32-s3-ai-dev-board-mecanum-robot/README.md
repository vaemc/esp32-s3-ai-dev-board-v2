# ESP32-S3 AI Dev Board · Mecanum Robot

本目录存放麦克纳姆轮遥控例程：

| 内容 | 路径 |
|------|------|
| ESP-IDF 工程 | [`esp32-s3-ai-dev-board-mecanum-robot-idf/`](esp32-s3-ai-dev-board-mecanum-robot-idf/) |
| 使用说明 | [`esp32-s3-ai-dev-board-mecanum-robot-idf/README.md`](esp32-s3-ai-dev-board-mecanum-robot-idf/README.md) / [`README.pdf`](esp32-s3-ai-dev-board-mecanum-robot-idf/README.pdf) |
| 预编译固件 | [`esp32-s3-ai-dev-board-mecanum-robot-idf/esp32-s3-ai-dev-board-mecanum-robot-idf.bin`](esp32-s3-ai-dev-board-mecanum-robot-idf/esp32-s3-ai-dev-board-mecanum-robot-idf.bin)（烧录地址 `0x0`） |

功能摘要：SoftAP 网页十方向遥控、GPIO38 云台（滑块 + 左 0° / 中 90° / 右 180°）、USB UVC 实时预览。摄像头 5V 由 **GPIO40 MOS 管**控制，**上电自动拉高 GPIO40 供电**；不用时请在网页关闭，避免发烫。总览见仓库根目录 [`README.md`](../README.md) / [`README.pdf`](../README.pdf)。
