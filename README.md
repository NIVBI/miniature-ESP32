# miniature-ESP32

用于学习嵌入式。起始日期：2026.12.25。

从 C 基础到 ESP32 嵌入式的学习仓库，记录练习代码、测试和项目笔记。

## 目录

- `c-basics/ring_buffer/`：固定容量环形缓冲区，含 C11 实现和边界测试。
- `c-basics/button_led_state_machine/`：非阻塞按键消抖 + LED 状态机，含 PC 模拟演示和边界测试。
- `hello_world/`：ESP-IDF 官方入门示例，用于验证 ESP32-S3 工具链。
- `嵌入式学习规划.md`：个人学习路线与阶段目标。

## 当前进度

- [x] 安装 ESP-IDF v5.5.2 与 VS Code 扩展，成功编译 ESP32-S3 `hello_world`。
- [x] 完成 C 环形缓冲区 `init / push / pop / is_full / is_empty` 及测试。
- [x] 完成纯 C 按键消抖 + LED 状态机，PC 模拟与 75 项边界检查通过。
- [ ] 用开发板烧录并查看 `hello_world` 的串口输出。
- [ ] 运行开发板的屏幕、六轴传感器和摄像头示例。
- [ ] 把按键消抖 + LED 状态机接到真实 GPIO 并在板上验证。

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
