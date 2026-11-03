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

No onboard LED or boot button.

## USB Camera

- Full-Speed UVC MJPEG cameras (same stack as `esp32-s3-ai-dev-board-test-idf`)
- Console uses UART; USB-Serial-JTAG is disabled so GPIO19/20 can be OTG Host
- Camera can be hot-plugged; insert before asking the AI to look

## Build

```sh
python3 scripts/build.py esp32-s3-ai-dev-board
```

Flash/monitor over UART (not the USB-JTAG port used for the camera).
