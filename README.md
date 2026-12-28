# miniature-ESP32

用于学习嵌入式。起始日期：2026.12.25。

从 C 基础到 ESP32 嵌入式的学习仓库，记录练习代码、测试和项目笔记。

## 目录

- `c-basics/ring_buffer/`：固定容量环形缓冲区，含 C11 实现和边界测试。
- `c-basics/button_led_state_machine/`：非阻塞按键消抖 + LED 状态机，含 PC 模拟演示和边界测试。
- `hello_world/`：ESP-IDF 官方入门示例，用于验证 ESP32-S3 工具链。
- `docs/W1-board-checkout.md`：W1 上板烧录、串口日志保存与故障排查步骤。
- `docs/weekly-time-log.md`：W1–W2 每日时间记录与升档/降档规则。
- `docs/pitfalls.md`：踩坑记录与上电前自检清单。
- `logs/`：串口日志、测试数据与演示证据。
- `嵌入式学习规划.md`：个人学习路线与阶段目标。

## 当前进度（2026-12-28，W1）

- [x] 安装 ESP-IDF v5.5.2 与 VS Code 扩展，成功编译 ESP32-S3 `hello_world`。
- [x] 完成 C 环形缓冲区 `init / push / pop / is_full / is_empty` 及测试。
- [x] 完成纯 C 按键消抖 + LED 状态机，PC 模拟与 75 项边界检查通过。
- [x] 建立 W1 上板清单、每日时间记录表与踩坑记录模板。
- [x] 用开发板烧录并查看 `hello_world` 的串口输出（COM5，USB-Serial/JTAG；日志 `logs/hello_world_boot.log`）。
- [ ] 运行开发板的屏幕、六轴传感器和摄像头示例。
- [ ] 把按键消抖 + LED 状态机接到真实 GPIO 并在板上验证。
- [ ] 填写 `docs/weekly-time-log.md` 与 `docs/pitfalls.md`（已记录坑 #1，还需至少 2 个）。

> 本机存在两份仓库副本：`D:\deepwork\embedded-plan`（较早，编译缓存指向此处）与 `F:\VScode\deepwork\embedded-plan`（当前维护版本）。在 `F:` 下直接 `idf.py flash` 会因 `build/` 缓存记录了 `D:` 路径而报路径不匹配，需在 `F:` 下 `idf.py fullclean` 后重编，或暂时在 `D:` 下烧录，并尽快统一为一份。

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
