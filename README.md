# miniature-ESP32

用于学习嵌入式。起始日期：2026.12.25。

从 C 基础到 ESP32 嵌入式的学习仓库，记录练习代码、测试和项目笔记。

## 目录

- `c-basics/ring_buffer/`：固定容量环形缓冲区，含 C11 实现和边界测试。
- `c-basics/button_led_state_machine/`：非阻塞按键消抖 + LED 状态机，含 PC 模拟演示和边界测试。
- `hello_world/`：ESP-IDF 官方入门示例，用于验证 ESP32-S3 工具链。
- `board/button_led/`：第一个板载实验——BOOT 按键（GPIO0）+ LCD 背光（GPIO1）消抖切换，复用 PC 侧 `button.c`。
- `docs/W1-board-checkout.md`：W1 上板烧录、串口日志保存与故障排查步骤。
- `docs/weekly-time-log.md`：W1–W2 每日时间记录与升档/降档规则。
- `docs/pitfalls.md`：踩坑记录与上电前自检清单。
- `docs/c-knowledge-map.md`：按项目阶段整理的 C 语言重点与自测题（边学边补）。
- `docs/official-examples.md`：微雪官方 ESP-IDF 示例运行记录与板载引脚速查。
- `logs/`：串口日志、测试数据与演示证据。
- `嵌入式学习规划.md`：个人学习路线与阶段目标。

## 当前进度（2026-12-28，W1）

- [x] 安装 ESP-IDF v5.5.2 与 VS Code 扩展，成功编译 ESP32-S3 `hello_world`。
- [x] 完成 C 环形缓冲区 `init / push / pop / is_full / is_empty` 及测试。
- [x] 完成纯 C 按键消抖 + LED 状态机，PC 模拟与 75 项边界检查通过。
- [x] 建立 W1 上板清单、每日时间记录表与踩坑记录模板。
- [x] 用开发板烧录并查看 `hello_world` 的串口输出（COM5，USB-Serial/JTAG；日志 `logs/hello_world_boot.log`）。
- [x] 编译并烧录 `board/button_led`：按官方示例用 LEDC PWM 驱动 GPIO1 背光，上电慢闪 3 次 + 自动演示，按 BOOT（USB-C 口右侧）切换整块屏幕亮/灭，串口打印真实电平 `GPIO1 level=1/0`，日志存 `logs/button_led_press.log`、`logs/button_led_auto_demo.log`（坑 #3–#6 已记录）。
- [x] 运行官方 `02_lvgl_qmi8658`：ST7789 屏幕 + QMI8658 六轴传感器均正常，日志 `logs/official_lvgl_qmi8658.log`（详见 `docs/official-examples.md`；摄像头示例留到 P3）。
- [ ] 录 30 秒演示视频，完成 10 分钟 AI 面试自测（`docs/pitfalls.md` 已记录 6 个坑，达标）。

> **统一工作目录**：只以 `F:\VScode\deepwork\embedded-plan` 为准；`D:\deepwork\embedded-plan` 是旧副本，不再维护。新工程 `board/button_led/sdkconfig.defaults` 已固定 `CONFIG_IDF_TARGET="esp32s3"` 与 `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`。

## 运行 PC 练习测试

在仓库根目录的 Windows PowerShell 中：

```powershell
cd c-basics\ring_buffer
cmd /c build_msvc.bat

cd ..\button_led_state_machine
cmd /c build_msvc.bat
```

最近一次结果：

```text
ring_buffer       PASS: 83 checks
button_led        PASS: 75 checks
```
