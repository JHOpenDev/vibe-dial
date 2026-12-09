/*
 * VibeDial — ESP32-S3 + EC11 审批控制器
 * 旋转 = 选择，短按 = Enter，双击 = 切换导航模式，长按 = Esc。
 * 只向当前前台窗口发送标准键盘输入，不自动识别或批准后台请求。
 */

#include <Arduino.h>
#include "config.h"
#include "EncoderDecoder.h"

#if EC11_USE_BLE
#include <BleKeyboard.h>
BleKeyboard keyboard(BLE_DEVICE_NAME, BLE_MANUFACTURER, 100);
#else
#include "USB.h"
#include "USBHIDKeyboard.h"
USBHIDKeyboard keyboard;
#endif

enum class NavigationMode : uint8_t { Vertical, Horizontal, Tab };
enum class ButtonPhase : uint8_t { Idle, FirstPress, AwaitSecond, SecondPress, LongPress };

EncoderDecoder encoder(EC11_STEPS_PER_DETENT, EC11_REVERSE);
portMUX_TYPE encoderMux = portMUX_INITIALIZER_UNLOCKED;
volatile int16_t pendingDetents = 0;
NavigationMode navigationMode = NavigationMode::Vertical;

ButtonPhase buttonPhase = ButtonPhase::Idle;
uint8_t lastRawButton = HIGH;
uint8_t debouncedButton = HIGH;
uint32_t rawButtonChangedAt = 0;
uint32_t buttonPressedAt = 0;
uint32_t firstButtonReleasedAt = 0;

void IRAM_ATTR onEncoderChange() {
  const uint8_t state = static_cast<uint8_t>((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
  const int8_t detent = encoder.update(state);
  if (detent == 0) return;
  // 有界队列防止异常信号造成长时间连续输出；事件不会在断线后保留。
  portENTER_CRITICAL_ISR(&encoderMux);
  if ((detent > 0 && pendingDetents < 32) || (detent < 0 && pendingDetents > -32)) {
    pendingDetents = static_cast<int16_t>(pendingDetents + detent);
  }
  portEXIT_CRITICAL_ISR(&encoderMux);
}

bool transportReady() {
#if EC11_USE_BLE
  return keyboard.isConnected();
#else
  return USB;
#endif
}

void releaseKeys() {
  keyboard.releaseAll();
}

void tapKey(uint8_t key, bool withShift = false) {
  if (!transportReady()) {
    Serial.println("DROP: keyboard is not connected");
    return;
  }
  if (withShift) keyboard.press(KEY_LEFT_SHIFT);
  keyboard.press(key);
  delay(HID_KEY_HOLD_MS);
  releaseKeys();
  delay(HID_KEY_HOLD_MS);
}

const char *modeName() {
  switch (navigationMode) {
    case NavigationMode::Vertical: return "Up/Down";
    case NavigationMode::Horizontal: return "Left/Right";
    case NavigationMode::Tab: return "Tab/Shift+Tab";
  }
  return "Unknown";
}

void cycleNavigationMode() {
  navigationMode = static_cast<NavigationMode>((static_cast<uint8_t>(navigationMode) + 1) % 3);
  Serial.printf("MODE: %s\n", modeName());
}

void navigate(int8_t direction) {
  if (!transportReady()) return;
  switch (navigationMode) {
    case NavigationMode::Vertical:
      tapKey(direction > 0 ? KEY_DOWN_ARROW : KEY_UP_ARROW);
      break;
    case NavigationMode::Horizontal:
      tapKey(direction > 0 ? KEY_RIGHT_ARROW : KEY_LEFT_ARROW);
      break;
    case NavigationMode::Tab:
      tapKey(KEY_TAB, direction < 0);
      break;
  }
  Serial.printf("NAV: %s %s\n", modeName(), direction > 0 ? "next" : "previous");
}

void confirmSelection() {
  Serial.println("CONFIRM: Enter");
  tapKey(KEY_RETURN);
}

void cancelSelection() {
  Serial.println("CANCEL: Esc");
  tapKey(KEY_ESC);
}

void consumeEncoderEvents() {
  portENTER_CRITICAL(&encoderMux);
  const int16_t detents = pendingDetents;
  pendingDetents = 0;
  portEXIT_CRITICAL(&encoderMux);

  if (!transportReady()) {
    if (detents != 0) Serial.println("DROP: rotation while disconnected");
    return;
  }
  const int8_t direction = detents > 0 ? 1 : -1;
  const int16_t count = detents > 0 ? detents : -detents;
  for (int16_t i = 0; i < count; ++i) navigate(direction);
}

void sendShortClick() {
  confirmSelection();
}

void onButtonPress(uint32_t now) {
  switch (buttonPhase) {
    case ButtonPhase::Idle:
      buttonPhase = ButtonPhase::FirstPress;
      buttonPressedAt = now;
      break;
    case ButtonPhase::AwaitSecond:
      if (now - firstButtonReleasedAt > DOUBLE_CLICK_MS) {
        sendShortClick();
        buttonPhase = ButtonPhase::FirstPress;
      } else {
        buttonPhase = ButtonPhase::SecondPress;
      }
      buttonPressedAt = now;
      break;
    default:
      break;
  }
}

void onButtonRelease(uint32_t now) {
  switch (buttonPhase) {
    case ButtonPhase::FirstPress:
      buttonPhase = ButtonPhase::AwaitSecond;
      firstButtonReleasedAt = now;
      break;
    case ButtonPhase::SecondPress:
      cycleNavigationMode();
      buttonPhase = ButtonPhase::Idle;
      break;
    case ButtonPhase::LongPress:
      buttonPhase = ButtonPhase::Idle;
      break;
    default:
      break;
  }
}

void pollButton(uint32_t now) {
  const uint8_t raw = digitalRead(PIN_ENC_SW);
  if (raw != lastRawButton) {
    lastRawButton = raw;
    rawButtonChangedAt = now;
  }

  if (raw != debouncedButton && now - rawButtonChangedAt >= BUTTON_DEBOUNCE_MS) {
    debouncedButton = raw;
    if (debouncedButton == LOW) onButtonPress(now);
    else onButtonRelease(now);
  }

  if ((buttonPhase == ButtonPhase::FirstPress || buttonPhase == ButtonPhase::SecondPress) &&
      now - buttonPressedAt >= LONG_PRESS_MS) {
    buttonPhase = ButtonPhase::LongPress;
    cancelSelection();
  }

  if (buttonPhase == ButtonPhase::AwaitSecond && now - firstButtonReleasedAt > DOUBLE_CLICK_MS) {
    buttonPhase = ButtonPhase::Idle;
    sendShortClick();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_ENC_SW, INPUT_PULLUP);

  encoder.begin(static_cast<uint8_t>((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B)));
  lastRawButton = debouncedButton = digitalRead(PIN_ENC_SW);
  rawButtonChangedAt = millis();

#if EC11_USE_BLE
  keyboard.begin();
  Serial.println("TRANSPORT: BLE; pair VibeDial on the Mac");
#else
  // USB 名称（VibeDial）来自固件目录的 build_opt.h：core 在 setup() 之前
  // 就已 USB.begin()，运行时再改 productName 为时已晚。
  keyboard.begin();
  USB.begin();
  Serial.println("TRANSPORT: USB HID");
#endif

  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), onEncoderChange, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), onEncoderChange, CHANGE);
  Serial.printf("VibeDial ready; MODE: %s\n", modeName());
}

void loop() {
  consumeEncoderEvents();
  pollButton(millis());
  delay(1);
}
