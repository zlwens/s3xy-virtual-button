# S3XY Virtual Button — ESP32-C3 Super Mini 固件

基于开源项目 Beat-YT/s3xy-virtual-button（上游提交 e8c9144），适配 ESP32-C3 Super Mini 编译。

## 引脚定义（已修改）

- 板载 BOOT 按钮：GPIO9，按下为低电平，内部上拉，30ms 消抖
- 板载蓝色 LED：GPIO8，低电平点亮
- 注意：上电瞬间按住 BOOT 会进入下载模式；正常启动后 BOOT 就是普通按键
- 个别批次板载 LED 是 WS2812（同样在 GPIO8），那种版本 LED 可能不按预期亮，但按钮功能不受影响

## 按键手势

- 单击：发送 single（为区分双击，松手后约 350ms 发出）
- 双击：发送 double
- 长按 700ms：发送 long（按住达到 700ms 立即发出，不用等松手）

## LED 状态

- 未连接 Commander：慢闪（配对/广播中）
- 已连接：常亮
- 发送动作：闪烁反馈（单击 1 次、双击 2 次、长按 1 次长闪）
- 未连接时按键：快速闪 3 次，表示没有发出去

## 刷机

推荐刷合并固件（包含 bootloader + 分区表 + 应用），地址 0x0：

- 文件：s3xy-button-esp32c3-supermini-merged-0x0.bin
- SHA256：43adbe49590819eb2ec85dff4e3798da348f26ff4f9f833e5287cb6594570492

用 esptool（把 COMx 换成你的串口，macOS/Linux 换成 /dev/ttyACM0 之类）：

```
esptool.py --chip esp32c3 --port COMx erase_flash
esptool.py --chip esp32c3 --port COMx write_flash 0x0 s3xy-button-esp32c3-supermini-merged-0x0.bin
```

也可以用 ESP Web Tools 等网页刷机工具，选择合并固件、地址填 0x0。

只刷应用固件（板子已有正确的 bootloader 和分区表时）：

- 文件：s3xy-button-esp32c3-supermini-app-0x10000.bin，地址 0x10000
- SHA256：75ffc470ef11a243b390f10f0a5df7435d175e481e9db2215fc7b0902e37d29d

如果电脑识别不到串口：按住 BOOT 按钮插 USB，识别后再松开，刷完按一下 RESET（EN）按钮重启。

首次刷入建议先 erase_flash，清除旧的蓝牙绑定信息，避免配对异常。

## 与 S3XY Commander 配对

1. 给 ESP32-C3 Super Mini 供电（USB 5V 即可），它会自动以 ENH_BTN 名称广播并进入配对模式，LED 慢闪。
2. 在 S3XY Commander 的 Buttons 菜单里选择 Add S3XY Button。
3. Commander 检测到后会自动绑定；连接成功 LED 变常亮。
4. 在 Commander / Enhance App 里给这个按钮的单击、双击、长按分别配置动作。
5. 第一次测试请在停车状态下进行，确认动作无误后再上路使用。

## 串口调试

USB 串口 115200 波特率。连接成功后发送 p / d / l 可分别模拟单击 / 双击 / 长按。

## 编译信息

- PlatformIO 平台锁定 espressif32@6.12.0（Arduino-ESP32 2.0.17 核心）：上游代码使用经典 BLE API（BLE2902.h），新版核心已移除该头文件。
- RAM 占用 11.8%，应用分区 Flash 占用 75.9%。
- 源码改动见 source-changes.patch（platformio.ini 目标板与引脚宏、src/main.cpp 按钮手势与 LED 逻辑）。
