# VibeDial — ESP32-S3 + EC11 Approval Controller

[中文](README.md) · [MIT License](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md)

Turn an EC11 rotary encoder into a standard USB/BLE keyboard for **foreground approval dialogs** in AI coding tools. Rotate to move between options and press to send Enter. USB HID is the default; no host companion app is required.

> This is not an automatic approver. It cannot inspect a dialog or select a background session. Always read the highlighted option before confirming, especially when a dialog offers “Always allow.”

## Wiring

| EC11 | ESP32-S3 |
|---|---|
| A | GPIO4 |
| B | GPIO5 |
| Encoder common C | GND |
| Switch terminal | GPIO6 |
| Other switch terminal | GND |

Pins are configurable in `firmware/vibe-dial/config.h`. The firmware uses internal pull-ups. Use 3.3V logic and avoid the native USB, strapping, flash, and PSRAM pins of your specific board.

## Controls

| Action | Result |
|---|---|
| Rotate clockwise | Next option |
| Rotate counterclockwise | Previous option |
| Short press | Enter once |
| Double-click | Cycle navigation mode; no Enter |
| Hold for 800ms | Esc once |

A short press can take about 305ms to confirm because the firmware distinguishes single- and double-clicks. Navigation modes cycle in this order and reset to vertical after reboot:

1. `Up / Down` — default, recommended for ZCode.
2. `Left / Right` — only for interfaces verified to support horizontal selection.
3. `Tab / Shift+Tab` — for native button focus, such as DeepSeek Harness Web.

## Compatibility status

| Interface | Recommended mode | UI evidence | Physical controller test |
|---|---|---|---|
| ZCode TUI | Vertical | Official source: Up/Down, Enter, Esc; initial choice is Deny | Pending |
| ZCode desktop dialog | Vertical | Official source supports arrows, Tab, Enter | Pending |
| DeepSeek Harness Web | Tab | Native buttons support Tab/Shift+Tab + Enter; arrows do not change the choice | Focus testing pending |
| Claude Code | Vertical first | Official documentation does not establish the complete rotate + Enter flow | Unverified |
| Cursor | Test first | No current official approval-key documentation found | Unverified |

Important limits:

- Only the foreground dialog receives input. Background terminals, desktops, and sessions are not discovered.
- DeepSeek Harness approval cards may not automatically receive focus. Enter in a focused details region can directly allow once.
- Claude Code uses Tab for additional behaviors such as comments; it is not a universal option-navigation key.
- Esc is not a uniform rejection key across applications.

## Build and upload

Install Arduino CLI, ESP32 Arduino core 3.0.3, and select **ESP32S3 Dev Module**. Run commands from the repository root.

The default configuration is USB:

```cpp
#define EC11_USE_BLE 0
```

Compile (the USB device name comes from [`firmware/vibe-dial/build_opt.h`](firmware/vibe-dial/build_opt.h); the core starts USB before `setup()`, so renaming at runtime has no effect):

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=default" \
  --warnings all \
  --build-path "$PWD/build/usb" \
  "$PWD/firmware/vibe-dial"
```

Replace the serial port with your own and upload:

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=default" \
  --warnings all \
  --upload -p /dev/cu.usbmodemXXXX \
  "$PWD/firmware/vibe-dial"
```

Use `arduino-cli board list` to identify the port. Do not erase flash for a normal firmware update.

## Optional BLE build

The upstream BLE library is not redistributed in this repository. Obtain the selected upstream revision and apply the three compatibility fixes:

```bash
git clone https://github.com/T-vK/ESP32-BLE-Keyboard.git \
  "$HOME/Arduino/libraries/ESP32-BLE-Keyboard"
git -C "$HOME/Arduino/libraries/ESP32-BLE-Keyboard" checkout b7aaf9b
python3 "$PWD/scripts/patch_ble_keyboard.py" \
  "$HOME/Arduino/libraries/ESP32-BLE-Keyboard" --write
```

The patch tool is a dry run by default, refuses unexpected upstream source, and is idempotent. Set `EC11_USE_BLE` to `1`, then build:

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=default" \
  --warnings all \
  --library "$HOME/Arduino/libraries/ESP32-BLE-Keyboard" \
  --build-path "$PWD/build/ble" \
  "$PWD/firmware/vibe-dial"
```

Pair the system with **VibeDial**. Do not use compiler extra-flag overrides to switch transports; edit the config header and use the normal build command.

## Calibration

- Reverse direction: set `EC11_REVERSE` to `true` or swap A/B.
- One detent emits multiple steps: increase `EC11_STEPS_PER_DETENT`.
- Several detents are needed for one step: decrease `EC11_STEPS_PER_DETENT`.
- Missed or reversed steps: check common ground, contacts, and wiring.
- Device name shows `ESP32S3_DEV` instead of `VibeDial`: `firmware/vibe-dial/build_opt.h` missing or not applied; key input is unaffected.
- Edited `build_opt.h` but the name is stale: arduino-cli's incremental cache does not rebuild the core for option-file changes; rebuild with `--clean` or a fresh `--build-path` before uploading.

## Tests

```bash
python3 -I -m unittest discover -s tests -p 'test_*.py'

mkdir -p build/tests
c++ -std=c++11 -Wall -Wextra -Werror \
  -Ifirmware/vibe-dial \
  tests/encoder_decoder_test.cpp \
  -o build/tests/encoder_decoder_test
./build/tests/encoder_decoder_test
```

## Verified so far

- Firmware has been uploaded and run on an ESP32-S3 QFN56 rev 0.2 with 8MB PSRAM.
- USB and BLE builds pass.
- A one-time diagnostic firmware plus a macOS event monitor captured `Down → Up → Right → Left → Tab → Shift+Tab → Enter → Esc`, verifying the S3-to-application HID path.
- Diagnostic auto-key code is not part of the production firmware.
- **Physical EC11 detent calibration and real approval-dialog compatibility remain to be verified.**

## License

Original project files are available under [MIT](LICENSE). Separately obtained third-party libraries retain their own rights and terms; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
