# ESP32-S3 AI Dev Board (no display)

ESP32-S3 N16R8 Wi-Fi voice board without LCD, based on the bread-compact-wifi-lcd audio path (simplex I2S + `NoAudioCodec`), plus USB UVC camera for MCP `self.camera.take_photo`.

## Pins

| Function | GPIO |
|---|---|
| MIC_I2S_SD | 18 |
| MIC_I2S_SCK | 8 |
| MIC_I2S_WS | 3 |
| SPK_I2S_DOUT | 9 |
| SPK_I2S_BCLK | 10 |
| SPK_I2S_LRC | 11 |
| SPK_I2S_CTRL (NS4168 channel select) | 12 |
| USB UVC DM | 19 |
| USB UVC DP | 20 |
| USB camera 5V MOSFET | **40** (HIGH = powered) |

This firmware leaves `BOOT_BUTTON_GPIO` / `BUILTIN_LED_GPIO` as `GPIO_NUM_NC` (no software button/LED). The board still has a physical **BOOT0 (IO0)** key used by `test-idf` for record/play; it is not wired into this XiaoZhi board variant. On `test-idf`, the web **Play** button speaks「欢迎使用ESP32 AI开发板」.

## USB Camera

- Board connector: **MX1.25**, wire order `5V · D− · D+ · GND` (GPIO19 = D− / DM, GPIO20 = D+ / DP)
- Camera 5V is gated by a MOSFET on **GPIO40**: HIGH = powered, LOW = off. This firmware pulls GPIO40 high when the camera stack starts. `mecanum-robot` also powers the camera at boot. On `test-idf`, use the **Open camera** button. Pull GPIO40 low when the camera is not in use so it does not heat up.
- Speaker external connector is also **MX1.25**
- Full-Speed UVC MJPEG cameras (same stack as `esp32-s3-ai-dev-board-test-idf`)
- Console uses UART; USB-Serial-JTAG is disabled so GPIO19/20 can be OTG Host
- Insert the camera before power-on; then ask the AI what it sees
- MCP tool used here: `self.camera.take_photo` (plus volume). Motor/GPIO MCP tools are **not** registered on this no-display firmware.
- For ST7789 240×240 + voice control of motor 1 / GPIO38 servo, use sibling `esp32-s3-ai-dev-board-xiaozhi-st7789-idf`.

## Power

- USB is for flash/debug only; it does **not** power motors, servos, or the 5V expansion rail.
- To drive motors/servos, connect an external **6–15V** Li-ion pack: **2 cells in series** recommended, **3 cells max**. Do not reverse polarity.

## Prebuilt firmware

Merged image (flash at **`0x0`**):

`esp32-s3-ai-dev-board-xiaozhi-esp32-idf/esp32-s3-ai-dev-board-xiaozhi-esp32-idf.bin`

## Build

```sh
python3 scripts/build.py esp32-s3-ai-dev-board
```

Flash/monitor over UART (not the USB-JTAG port used for the camera). Requires **ESP-IDF ≥ 6.0.1**, recommended **v6.1**.
