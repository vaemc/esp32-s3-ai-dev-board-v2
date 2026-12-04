# ESP32-S3 AI Dev Board（ST7789 + 语音控制电机 / 舵机）

ESP32-S3 N16R8 小智语音板。屏幕为 **ST7789 240×240** SPI LCD，并在设备端 MCP 里接上第 1 路电机和 GPIO38 舵机，可以用语音直接控制。

引脚与供电和仓库根目录 [`README.md`](../../../../README.md) 的「硬件引脚速查」「供电与接线」一致。

## 引脚

| 功能 | GPIO |
|---|---|
| MIC_I2S_SD | 18 |
| MIC_I2S_SCK | 8 |
| MIC_I2S_WS | 3 |
| SPK_I2S_DOUT | 9 |
| SPK_I2S_BCLK | 10 |
| SPK_I2S_LRC | 11 |
| SPK_I2S_CTRL（NS4168 声道选择） | 12 |
| LCD SCL（SCLK） | 4 |
| LCD SDA（MOSI） | 5 |
| LCD RST | 6 |
| LCD DC | 7 |
| LCD CS | 15 |
| LCD BLK | 16 |
| USB UVC DM | 19 |
| USB UVC DP | 20 |
| 电机 1 IN1 / IN2 | 13 / 14 |
| 舵机信号 | 38 |

板上没有独立 LED 和 BOOT 键。扩展口 GPIO4/5/6/7/15/16 已被屏幕占用，舵机请接 **GPIO38**。

## 屏幕

- 驱动：**ST7789**，240×240，SPI mode 3，RGB，颜色反转
- 背光：GPIO16 PWM
- 杜邦线建议保持 20 MHz。这块屏的可视窗口从第 0 行开始，`DISPLAY_OFFSET_Y` 保持 0。改成 80 会把状态栏推到屏幕中部

## 语音 MCP

说完唤醒词后可以直接说下面这些话。云端会调用对应的设备端工具：

| 你说 | 工具 | 动作 |
|---|---|---|
| 电机正转 | `self.motor.forward` | GPIO13 高、GPIO14 低，全速正转 |
| 电机反转 | `self.motor.reverse` | GPIO13 低、GPIO14 高，全速反转 |
| 电机停止 / 电机停止转动 | `self.motor.stop` | GPIO13、GPIO14 都拉低 |
| 舵机转动到 80 度 | `self.servo.set_angle` | GPIO38 转到指定角度（0–180，例如 80 或 110） |
| 舵机回中 | `self.servo.center` | GPIO38 转到 90 度 |

电机只控制第 1 路（左前 M1）。舵机为 50 Hz、500–2500 µs 对应 0–180°，上电默认停在 90 度。电机上电默认停止。

## USB 摄像头

- 端子 **MX1.25**，线序 `5V · D− · D+ · GND`（GPIO19 = D−，GPIO20 = D+）
- 扬声器外接端子同样是 **MX1.25**
- Full-Speed UVC MJPEG
- 日志走 UART；USB-Serial-JTAG 已关闭，GPIO19/20 留给 OTG Host
- 上电前插好摄像头后，可以问「你看到了什么」

## 供电

- USB **只用于烧录和调试**，不给电机、舵机和扩展口 5V 供电。
- 要转电机 / 舵机，必须外接 **6–15V** 锂电池：推荐 **2 节串联**，最多 3 节。正负极不能接反。
- 只插 USB 时可以对话、亮屏，但电机不会转，舵机一般也不动。

## 编译

```sh
get_idf_v6.1
python3 scripts/build.py esp32-s3-ai-dev-board
idf.py -p PORT flash monitor
```

烧录和串口日志走 UART，不要占用摄像头的 USB 口。
