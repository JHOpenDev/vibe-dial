# Third-party notices

## ESP32-BLE-Keyboard

The optional BLE build uses [T-vK/ESP32-BLE-Keyboard](https://github.com/T-vK/ESP32-BLE-Keyboard), version 0.3.2, upstream commit `b7aaf9b`.

This repository does **not** include the upstream library source. `scripts/patch_ble_keyboard.py` applies only these three changes to a copy obtained by the user:

1. Replace `BLEDevice::init(deviceName)` with the arduino-esp32 core 3.x compatible `String(...)` call.
2. Replace the manufacturer `setValue(std::string)` call with the byte-buffer overload supported by core 3.x.
3. Replace `ESP_LE_AUTH_REQ_SC_MITM_BOND` with `ESP_LE_AUTH_BOND` to avoid the ESP32-C3/S3 Bluedroid SMP failure that causes macOS to silently discard HID reports.

Relevant upstream issue references:

- [espressif/arduino-esp32#7364](https://github.com/espressif/arduino-esp32/issues/7364)
- [T-vK/ESP32-BLE-Keyboard#169](https://github.com/T-vK/ESP32-BLE-Keyboard/issues/169)

The upstream repository did not contain a standalone license file when checked on 2026-12-10. Its source and rights remain with its respective authors; the MIT license of this repository covers this project's original files, not upstream code separately obtained by users.

## ESP32 Arduino core and libraries

The firmware uses Espressif's arduino-esp32 core and its USB/BLE APIs. These dependencies are obtained through their respective package managers and are not redistributed here.
