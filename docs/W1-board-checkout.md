# W1 上板烧录与验证清单（阶段 0）

对应《嵌入式学习规划》阶段 0（W1–W2，12/28–1/10）：**环境 → 首次上板 → LED → 按键 → 串口打印 → 演示视频**。

## 当前状态（2026-12-28 核对）

- [x] ESP-IDF v5.5.2 已安装并激活：`C:\Espressif\v5.5.2\esp-idf`；`idf.py --version` 输出 `ESP-IDF v5.5.2`。
- [x] `hello_world` 已编译：`hello_world/build/hello_world.bin`、`bootloader/bootloader.bin`、`partition_table/partition-table.bin` 均存在。
- [x] PC 侧练习已通过：环形缓冲区 83 项、按键消抖 + LED 状态机 75 项检查。
- [ ] **串口状态**：当前系统仅识别到蓝牙虚拟串口 `COM3` / `COM4`（`BTHENUM`），**没有检测到开发板的 USB 串口**。上板前需先确认板子已通过 USB-C **数据线**接到电脑，并装好板载 USB-UART 驱动。

## 步骤 1｜确认硬件与线材

1. 板子应为 **微雪 ESP32-S3-LCD-2-C（带 OV5640 摄像头版本）**；基础版 `-C` 以外不含摄像头。
2. 用能传数据的 USB-C 线连接板子与电脑（很多附赠线只能充电，表现为插上无任何 COM 口）。
3. 前期只用 USB 供电；接线、插拔杜邦线、动摄像头排线前先断电；GPIO 只接 3.3V 逻辑，不要接 5V。

## 步骤 2｜找到开发板的 COM 口

在 PowerShell 中执行：

```powershell
Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match 'COM\d+' } | Select-Object Name, DeviceID | Format-Table -AutoSize
```

- 找**新出现的、名字里带 USB-SERIAL / CH343 / CH340 / CP210x / USB UART** 的 COM 口，不要用 `BTHENUM` 的蓝牙串口。
- 也可以在「设备管理器 → 端口 (COM 和 LPT)」里看，拔插一次 USB 线观察哪个端口消失又出现。
- 若没有新 COM 口：依次换数据线 → 换 USB 口 → 安装板载 USB-UART 芯片驱动（以微雪文档标注的芯片型号为准）→ 换另一台电脑排除端口故障。

## 步骤 3｜烧录 `hello_world` 并保存启动日志

在 PowerShell 中（把 `COMx` 换成上一步找到的串口号）：

```powershell
cd F:\VScode\deepwork\embedded-plan\hello_world
. "C:\Espressif\tools\Microsoft.v5.5.2.PowerShell_profile.ps1"
idf.py -p COMx flash monitor
```

保存串口启动日志到 `logs/hello_world_boot.log`（`monitor` 中按 `Ctrl+]` 退出）：

```powershell
idf.py -p COMx flash monitor 2>&1 | Tee-Object -FilePath ..\logs\hello_world_boot.log
```

如果 `Tee-Object` 缓冲导致日志不全，就先 `idf.py -p COMx flash monitor`，再手动把串口输出从终端复制到 `logs/hello_world_boot.log`。

**预期能看到的关键输出**（以实际为准）：

```text
Hello world!
This is esp32s3 chip with 2 CPU core(s), WiFi/BT/BLE, silicon revision v...
16MB flash
Minimum free heap size: ... bytes
Restarting in 10 seconds...
```

把实际的芯片型号、Flash 大小、最小空闲堆记进 README 或 `docs/pitfalls.md` 的环境栏，后面所有调试都要用。

### 烧录常见故障

| 现象 | 优先排查 |
|---|---|
| 找不到串口 | 数据线只能充电 / 驱动未装 / 用了蓝牙串口 |
| 一直 `Connecting........` | 换 USB 口与数据线；确认无其他程序（串口监视器、VS Code 终端）占用该 COM 口；必要时按住 BOOT 再点复位 |
| `Failed to connect` 或超时 | 检查线材与供电；确认选择了 `esp32s3` 目标（`idf.py set-target esp32s3`） |
| 烧录成功但无串口输出 | 波特率与 `idf.py monitor` 一致（默认 115200）；检查 `sdkconfig` 的 console 通道配置；确认没有把 USB-UART 接到错误引脚 |
| 反复重启 | 看 `monitor` 里的 panic / rst 原因；检查供电不足或看门狗 |

## 步骤 4｜按顺序完成上板三件事

按顺序推进，不要一次改一堆东西；每完成一步就提交一次 commit。

1. **点亮 LED**：在 `hello_world` 或新建最小 ESP-IDF 工程里用 `gpio_set_direction` / `gpio_set_level` 点灯。
   - 引脚号和有效电平**必须**查微雪 ESP32-S3-LCD-2 原理图与官方示例，不要照抄其他开发板；板载 LED 可能与某个 GPIO 或 SPI 引脚复用。
2. **按键控制 LED + 消抖**：先用轮询，再加消抖。PC 侧 `c-basics/button_led_state_machine/` 已经把消抖逻辑写清楚，上板时只需替换两处输入：
   - `raw_pressed` ← 读取按键 GPIO 电平（BOOT 按键常为低电平有效，以原理图为准）；
   - `now_ms` ← 周期采样的单调毫秒时间戳。
   - 不要在中断里阻塞延时消抖。
3. **串口打印状态变化**：每次 LED 状态切换打印时间戳与新状态，保存一段日志到 `logs/`。

> 参考《嵌入式学习规划》阶段 0「上板顺序」：官方示例 → 点亮 LED → 按键控制 LED（先轮询，再消抖）→ 串口打印状态。若板子还没到货，先在 PC 上读 ESP-IDF 官方 GPIO / FreeRTOS 文档，不要改学新语言或再买第二块板。

## 步骤 5｜W1 验收清单

- [ ] 开发板运行官方 `hello_world`，`logs/hello_world_boot.log` 已保存。
- [ ] 点亮 LED，按键切换 LED 状态并加消抖。
- [ ] 串口打印每次状态变化，日志已保存。
- [ ] 录制 30 秒演示视频，README 写清接线与运行命令。
- [ ] `docs/pitfalls.md` 记录至少 3 个坑（现象 + 根因）。
- [ ] `docs/weekly-time-log.md` 填好 W1 每日实际小时与产物。
- [ ] 10 分钟 AI 面试官自测：指针加减、数组与指针的区别、为什么中断共享的标志要加 `volatile`、轮询和中断的取舍；答不上的回查官方文档。
- [ ] 立一个周 commit，把以上材料推到 `origin`。

**过关标准**：合上 AI 和教程，能口头解释上面 4 个概念；说不清就留一周补基础，不要急着进项目 1。
