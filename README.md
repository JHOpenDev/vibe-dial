# VibeDial — ESP32-S3 + EC11 审批控制器

[English](README.en.md) · [MIT License](LICENSE) · [第三方说明](THIRD_PARTY_NOTICES.md)

把 EC11 变成标准 USB/BLE 键盘：旋转选择审批选项，短按发送 Enter。用于 **当前前台** 的 ZCode、DeepSeek Harness、Claude Code、Cursor 等工具中支持键盘操作的审批弹窗。

默认使用 ESP32-S3 原生 **USB HID**，不需要电脑端后台程序。BLE 为可选构建。

> 这不是自动批准器。设备不知道弹窗内容，也不会定位后台会话。每次确认前都应看清实际选项，尤其不要误选“始终允许”。

## 功能

- 完整 AB 相状态机，支持快速旋转、回弹抖动和非法跳变过滤。
- 每格步数、旋转方向和引脚可配置。
- 三种导航模式：`Up/Down`、`Left/Right`、`Tab/Shift+Tab`。
- 确认键独立消抖，不长按连发。
- USB 与 BLE 互斥输出，避免重复审批。
- BLE 断线时不排队保存输入，避免重连后批准旧请求。
- 本机单元测试覆盖旋转解码和 BLE 补丁脚本。

## 接线

默认引脚位于 [`firmware/vibe-dial/config.h`](firmware/vibe-dial/config.h)。

| EC11 | ESP32-S3 |
|---|---|
| A | GPIO4 |
| B | GPIO5 |
| 编码器公共端 C | GND |
| 按压开关一端 | GPIO6 |
| 按压开关另一端 | GND |

- 裸 EC11 使用 S3 内部上拉，无需额外上拉电阻。
- 带 VCC 的模块按模块要求接 **3.3V**；不要把 5V 信号送入 GPIO。
- S3 原生 USB 使用 GPIO19/20；还应避开实际板型的启动、Flash、PSRAM 引脚。
- 有两个 USB 口的板子，使用标注为 **USB / OTG / Native USB** 的口。

## 操作

| 操作 | 输出 |
|---|---|
| 顺时针旋转一格 | 下一项 |
| 逆时针旋转一格 | 上一项 |
| 短按后松开 | Enter 一次 |
| 双击 | 切换导航模式，不发送 Enter |
| 按住 800ms | Esc 一次，松开不再发送 Enter |

短按 Enter 最长等待约 305ms（消抖 + 双击窗口），用于区分确认和模式切换。

导航模式按以下顺序循环，复位后回到竖向模式：

1. **竖向**：`Up / Down`，默认，适合 ZCode。
2. **横向**：`Left / Right`，只用于实测支持左右选择的界面。
3. **Tab**：`Tab / Shift+Tab`，用于 DeepSeek Harness Web 等原生按钮焦点导航。

串口 115200 波特率输出 `MODE`、`NAV`、`CONFIRM` 和 `CANCEL`。

## 工具兼容性与边界

“界面源码支持某组键”与“实体控制器已完成真实弹窗联调”是两件事。

| 工具/界面 | 推荐模式 | 已确认的界面行为 | 本控制器真实弹窗 |
|---|---|---|---|
| ZCode TUI | 竖向 | 官方源码明确为 Up/Down、Enter、Esc；初始选择为 Deny | 待验证 |
| ZCode 桌面 PermissionDialog | 竖向 | 官方源码支持四向键、Tab、Enter；Esc 不是所有分支的统一拒绝键 | 待验证 |
| DeepSeek Harness Web | Tab | 原生按钮支持 Tab/Shift+Tab + Enter；方向键不切换选项，Esc 拒绝 | 待验证，尤其焦点 |
| Claude Code | 竖向优先 | 部分本地资源存在方向键提示；官方文档不足以证明完整旋转 + Enter 流程 | 未验证 |
| Cursor | 待实测 | 未找到现行官方审批键位依据 | 未验证 |

必须注意：

- **只操作前台弹窗**：不能定位后台终端、另一桌面或另一会话。
- **DeepSeek Harness 焦点**：审批卡不一定自动取得焦点。详情滚动区聚焦时，裸 Enter 会直接“允许一次”，不要盲目连按。
- **Claude Code 的 Tab 有特殊含义**：可能打开评论框，不应当作通用选项切换键。
- **Esc 不跨工具统一**：某些界面会拒绝，某些只关闭窗口或没有作用。
- 本项目不直接点击飞书卡片，也不代替 DSH 原生 `approval/request` 适配器。

界面依据：

- ZCode TUI：[`app-approval.ts`](https://github.com/zai-org/ZCode/blob/main/apps/zcode-cli/packages/tui/src/app-approval.ts)、[`app-approval-panel.tsx`](https://github.com/zai-org/ZCode/blob/main/apps/zcode-cli/packages/tui/src/app-approval-panel.tsx)
- ZCode 桌面：[`PermissionDialog.tsx`](https://github.com/zai-org/ZCode/blob/main/packages/ui/src/PermissionDialog.tsx)
- DSH：[`ApprovalCard.tsx`](https://github.com/deepseek-ai/deepseek-harness/blob/master/packages/client/ui-approval/src/client/ApprovalCard.tsx)
- Claude Code：[Interactive mode](https://code.claude.com/docs/en/interactive-mode#general-controls)、[Permissions](https://code.claude.com/docs/en/permissions#add-a-comment-when-you-answer-a-permission-prompt)

## 构建准备

- Arduino CLI 2.x（本项目也用 1.5.2-rc.1 验证过）
- ESP32 Arduino core **3.0.3**
- 开发板：**ESP32S3 Dev Module**
- USB OTG / TinyUSB 模式

以下命令在仓库根目录执行，假设 `arduino-cli`、`python3` 和 `c++` 已在 `PATH`。

## USB HID（默认）

确认 `config.h`：

```cpp
#define EC11_USE_BLE 0
```

编译（USB 设备名来自 [`firmware/vibe-dial/build_opt.h`](firmware/vibe-dial/build_opt.h)；core 在 `setup()` 之前就已启动 USB，运行时改名无效）：

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=default" \
  --warnings all \
  --build-path "$PWD/build/usb" \
  "$PWD/firmware/vibe-dial"
```

上传（把端口替换为实际值；Windows 使用对应 COM 口）：

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=default" \
  --warnings all \
  --upload -p /dev/cu.usbmodemXXXX \
  "$PWD/firmware/vibe-dial"
```

正常重刷不要擦除 Flash。串口编号可能在 TinyUSB 和下载模式之间变化，先用 `arduino-cli board list` 确认。

### 重刷与下载模式恢复

如果 TinyUSB 固件再次上传时提示 `No serial data received`，可用 1200bps 连接触发下载模式：

```bash
python3 -I -c \
  'import serial,time; s=serial.Serial("/dev/cu.usbmodemXXXX",1200); time.sleep(0.5); s.close(); time.sleep(2)'
```

也可以按住 BOOT、点一下 RESET、松开 BOOT，然后上传。

若烧录后仍停在 `USB JTAG/serial debug unit`，可点 RESET，或运行：

```bash
python3 -m esptool --port /dev/cu.usbmodemXXXX --after hard_reset run
```

命令末尾可能因 USB 重新枚举报告端口消失；随后应出现新的串口和 HID 键盘。不要把“写入哈希成功”和“固件已正常运行”混为一谈。

## BLE HID（可选）

上游库不随本仓库再分发。获取指定版本并应用三处补丁：

```bash
git clone https://github.com/T-vK/ESP32-BLE-Keyboard.git \
  "$HOME/Arduino/libraries/ESP32-BLE-Keyboard"
git -C "$HOME/Arduino/libraries/ESP32-BLE-Keyboard" checkout b7aaf9b
python3 "$PWD/scripts/patch_ble_keyboard.py" \
  "$HOME/Arduino/libraries/ESP32-BLE-Keyboard" --write
```

补丁脚本默认只检查、不写入；`--write` 才会修改调用者提供的库。重复执行是幂等的，遇到意外上游版本会拒绝修改。

把 `config.h` 改为 `#define EC11_USE_BLE 1`，然后：

```bash
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:CDCOnBoot=cdc,USBMode=default" \
  --warnings all \
  --library "$HOME/Arduino/libraries/ESP32-BLE-Keyboard" \
  --build-path "$PWD/build/ble" \
  "$PWD/firmware/vibe-dial"
```

在系统蓝牙设置中配对 **VibeDial**。补丁将认证改为 `ESP_LE_AUTH_BOND`，规避 S3 上 macOS 静默丢弃 HID 报文的问题。

**不要**用 `--build-property compiler.cpp.extra_flags=-D...` 或覆盖 `build.extra_flags` 切换 BLE；实测可能破坏 core 的正常构建/链接。只改 `config.h` 后正常编译。

## 校准与排障

| 现象 | 处理 |
|---|---|
| 转向相反 | `EC11_REVERSE` 改为 `true`，或交换 A/B |
| 一格走多项 | 增大 `EC11_STEPS_PER_DETENT`，例如 4 → 8 |
| 多格才走一项 | 减小该值，例如 4 → 2 或 1 |
| 快速旋转漏步、随机反向 | 检查公共地、接触和线缆 |
| USB 没有键盘设备 | 使用原生 USB 口和数据线，确认 FQBN 含 `USBMode=default` |
| 设备名显示 `ESP32S3_DEV` 而不是 `VibeDial` | `firmware/vibe-dial/build_opt.h` 缺失或未生效；按键功能不受影响 |
| 修改了 `build_opt.h` 但设备名没变 | arduino-cli 增量缓存不会因选项文件重编核心；用 `--clean` 或新的 `--build-path` 重新构建再上传 |
| BLE 已连接但无输入 | 确认三处补丁已应用；必要时删除系统配对后重配 |

## 测试

Python 补丁脚本测试：

```bash
python3 -I -m unittest discover -s tests -p 'test_*.py'
```

EC11 解码器测试：

```bash
mkdir -p build/tests
c++ -std=c++11 -Wall -Wextra -Werror \
  -Ifirmware/vibe-dial \
  tests/encoder_decoder_test.cpp \
  -o build/tests/encoder_decoder_test
./build/tests/encoder_decoder_test
```

## 当前验证记录

- 已在 ESP32-S3 QFN56 rev 0.2、8MB PSRAM 板卡上烧录运行。
- USB 与 BLE 构建均通过；BLE 上游依赖可能产生 legacy ADC 弃用警告。
- 已通过一次性固件和 macOS 事件监听实际捕获：`Down → Up → Right → Left → Tab → Shift+Tab → Enter → Esc`。
- 一次性自检代码未包含在正式固件中。
- **EC11 实物的每格步数、方向以及各工具真实审批弹窗仍待验证。**

## 目录

```text
firmware/vibe-dial/   Arduino 固件与配置
scripts/                 BLE 上游补丁工具
tests/                   C++ 与 Python 单元测试
LICENSE                  本项目 MIT 许可证
THIRD_PARTY_NOTICES.md   第三方依赖与补丁说明
```

## License

本项目原创代码和文档以 [MIT](LICENSE) 发布。单独获取的第三方库遵循其自身权利和许可，详见 [第三方说明](THIRD_PARTY_NOTICES.md)。
