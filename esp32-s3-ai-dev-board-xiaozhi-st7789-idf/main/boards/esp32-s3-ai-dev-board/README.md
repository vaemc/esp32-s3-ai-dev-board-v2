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
| LCD RST | 6（省 IO：改接 5V） |
| LCD DC | 7 |
| LCD CS | 15（省 IO：改接 GND） |
| LCD BLK | 16（省 IO：改接 5V） |
| USB UVC DM | 19 |
| USB UVC DP | 20 |
| 摄像头 5V MOS 管开关 | **40**（拉高供电） |
| 电机 1 IN1 / IN2 | 13 / 14 |
| 舵机信号 | 38 |

板上没有独立状态 LED 和 BOOT 软件键。板载 **WS2812B ×2（GPIO39）** 本固件不驱动，请用 `test-idf` 网页「灯珠」Tab 测试。喇叭自检请用 `test-idf`「音频」Tab 点「播放测试音」，应听到「欢迎使用ESP32 AI开发板」。默认同 GPIO4/5/6/7/15/16 给屏幕；省 IO 接法只占用 GPIO4/5/7。舵机请接 **GPIO38**。

## 屏幕

- 驱动：**ST7789**，240×240，SPI mode 3，RGB，颜色反转
- 杜邦线建议保持 20 MHz。这块屏的可视窗口从第 0 行开始，`DISPLAY_OFFSET_Y` 保持 0。改成 80 会把状态栏推到屏幕中部
- **VCC 按屏幕规格选 3.3V 或 5V。** 很多模组两种电压都能用；少数只标 3.3V 就只接 3.3V。不确定时问屏幕卖家，或看屏幕背面有没有 3.3V / 5V 的丝印、贴纸。SCL / SDA / DC 是 3.3V 逻辑，不要接到 5V。VCC / RST / BLK 不要接到 6–15V 电池

### 引脚接法对照

| 屏幕丝印 | 全 GPIO 接法（默认可调背光） | 省 IO 接法 | 说明 |
|---|---|---|---|
| VCC | 3.3V 或 5V（看模组） | 同左 | 按屏幕参数选：问卖家，或看背面丝印 / 贴纸。约一半模组 3.3V / 5V 都支持。不要接到 6–15V 电池 |
| GND | GND | GND | 共地 |
| SCL | GPIO4 | GPIO4 | 必须接 MCU |
| SDA | GPIO5 | GPIO5 | 必须接 MCU |
| DC | GPIO7 | GPIO7 | 必须接 MCU |
| RST | GPIO6 | **5V** | 低有效。接到 5V 一直使能，省 GPIO6 |
| CS | GPIO15 | **GND** | 低有效。接地一直片选，省 GPIO15 |
| BLK | GPIO16（PWM） | **5V** | 接到 5V 背光常亮，省 GPIO16；语音调亮度无效 |

省 IO 接法**可能需要改代码**。默认固件仍占用 GPIO6 / 15 / 16。要把这三脚空出来，或上电不亮 / 花屏时，在本目录 `config.h` 把对应宏改成 `GPIO_NUM_NC` 再编译。背光改成 `GPIO_NUM_NC` 时，还要在 `esp32_s3_ai_dev_board.cc` 里不要再创建 `PwmBacklight`：

| 省 IO 接线 | 宏 | 改成 |
|---|---|---|
| RST → 5V | `DISPLAY_SPI_RESET_PIN` | `GPIO_NUM_NC` |
| CS → GND | `DISPLAY_SPI_CS_PIN` | `GPIO_NUM_NC` |
| BLK → 5V | `DISPLAY_BACKLIGHT_PIN` | `GPIO_NUM_NC` |

扩展口 5V 依赖外接 6–15V 电池；只插 USB 时若屏不亮，把 VCC / RST / BLK 改接到 3.3V。模组只标 3.3V 时，这三根都接 3.3V，不要接 5V。

更细的接线示意和排错见仓库根目录 [`README.md`](../../../../README.md)「屏幕怎么接」。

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
- 摄像头 5V 由 **GPIO40** 经 MOS 管开关：**拉高才供电，拉低断电**。本固件初始化摄像头时会自动拉高 GPIO40。`mecanum-robot` 上电也会自动拉高 GPIO40。`test-idf` 网页需手动点「打开摄像头」。**不用摄像头时请拉低 GPIO40 断电，防止发烫。**
- 扬声器外接端子同样是 **MX1.25**
- Full-Speed UVC MJPEG
- 日志走 UART；USB-Serial-JTAG 已关闭，GPIO19/20 留给 OTG Host
- 上电前插好摄像头后，可以问「你看到了什么」

## 供电

- USB **只用于烧录和调试**，不给电机、舵机和扩展口 5V 供电。
- 要转电机 / 舵机，必须外接 **6–15V** 锂电池：推荐 **2 节串联**，最多 3 节。正负极不能接反。
- 只插 USB、VCC 接到 3.3V 时可以对话、亮屏，但电机不会转，舵机一般也不动。RST / BLK 若接 5V，需要外接电池后扩展口 5V 才有效。

## 编译

```sh
get_idf_v6.1
python3 scripts/build.py esp32-s3-ai-dev-board
idf.py -p PORT flash monitor
```

烧录和串口日志走 UART，不要占用摄像头的 USB 口。
