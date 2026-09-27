# ESP32-S3 AI Dev Board (no display)

ESP32-S3 N16R8 Wi-Fi voice board without LCD, based on the bread-compact-wifi-lcd audio path (simplex I2S + `NoAudioCodec`).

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

No onboard LED or boot button.

## Build

```sh
python3 scripts/build.py esp32-s3-ai-dev-board
```
