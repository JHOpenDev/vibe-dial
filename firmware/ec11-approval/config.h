#pragma once

#include <Arduino.h>

// 0 = S3 原生 USB HID（默认）；1 = BLE HID。两种输出互斥，避免重复审批。
#ifndef EC11_USE_BLE
#define EC11_USE_BLE 0
#endif

// EC11 另一端接 GND；不要直接照搬 C3 的引脚表。
constexpr uint8_t PIN_ENC_A = 4;
constexpr uint8_t PIN_ENC_B = 5;
constexpr uint8_t PIN_ENC_SW = 6;

// 常见 EC11 每格 4 个有效边沿；一格走多项就增大，多格才走一项就减小。
constexpr int16_t EC11_STEPS_PER_DETENT = 4;
constexpr bool EC11_REVERSE = false;

constexpr uint32_t BUTTON_DEBOUNCE_MS = 25;
constexpr uint32_t DOUBLE_CLICK_MS = 280;
constexpr uint32_t LONG_PRESS_MS = 800;
constexpr uint32_t HID_KEY_HOLD_MS = 12;

constexpr const char *BLE_DEVICE_NAME = "EC11-Approval";
constexpr const char *BLE_MANUFACTURER = "JH";
