# W1 上板烧录与验证清单（阶段 0）

对应《嵌入式学习规划》阶段 0（W1–W2，12/28–1/10）：**环境 → 首次上板 → LED → 按键 → 串口打印 → 演示视频**。

## 当前状态（2026-12-28 核对）

- [x] ESP-IDF v5.5.2 已安装并激活：`C:\Espressif\v5.5.2\esp-idf`；`idf.py --version` 输出 `ESP-IDF v5.5.2`。
- [x] `hello_world` 已编译：`hello_world/build/hello_world.bin`、`bootloader/bootloader.bin`、`partition_table/partition-table.bin` 均存在。
- [x] PC 侧练习已通过：环形缓冲区 83 项、按键消抖 + LED 状态机 75 项检查，并已推送到 GitHub（`origin/main` = `bcb0e7b`）。
- [x] 微雪官方文档核对：ESP32-S3-LCD-2 要求 ESP-IDF ≥ V5.5.0，本机 v5.5.2 匹配；板子分 V1/V2 硬件版本，原理图与示例见下方官方链接。
- [x] **串口（17:50 复查）**：板子已接入，识别为 `USB 串行设备 (COM5)`，`VID_303A&PID_1001` 即 ESP32-S3 原生 USB-Serial/JTAG，无需 CH34x 驱动。蓝牙串口 `COM3` / `COM4` 不要选。
- [x] **首次上板已完成**：`idf.py -p COM5 flash` 成功；芯片 ESP32-S3 (QFN56) rev v0.2，8MB PSRAM，40MHz，MAC `c4:9e:7e:0f:83:cc`；启动日志已存 `logs/hello_world_boot.log`，输出 `Hello world!`、`Minimum free heap size: 392752 bytes`。
- [x] 修正 Flash size 配置：`board/button_led/sdkconfig.defaults` 固定 `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`，启动日志 `SPI Flash Size : 16MB`，2MB 警告消失（坑 #1）。

## 步骤 1｜确认硬件与线材

1. 板子应为 **微雪 ESP32-S3-LCD-2-C（带 OV5640 摄像头版本）**；基础版 `-C` 以外不含摄像头。
2. 用能传数据的 USB-C 线连接板子与电脑（很多附赠线只能充电，表现为插上无任何 COM 口）。
3. 前期只用 USB 供电；接线、插拔杜邦线、动摄像头排线前先断电；GPIO 只接 3.3V 逻辑，不要接 5V。

## 步骤 2｜找到开发板的 COM 口

> 注意：`Get-CimInstance`、`idf.py` 都是 **PowerShell** 命令，不要在运行提示符是 `C:\Users\洪>` 的 CMD 里执行。打开 PowerShell 的方式：`Win + R` 输入 `powershell` 回车；或在 VS Code 终端里选择 PowerShell。CMD 下想快速看串口可运行 `mode`。

在 PowerShell 中执行：

```powershell
Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match 'COM\d+' } | Select-Object Name, DeviceID | Format-Table -AutoSize
```

- 找**新出现的、名字里带 USB-SERIAL / CH343 / CH340 / CP210x / USB UART** 的 COM 口，不要用 `BTHENUM` 的蓝牙串口。
- 也可以在「设备管理器 → 端口 (COM 和 LPT)」里看，拔插一次 USB 线观察哪个端口消失又出现。
- 若没有新 COM 口：依次换数据线 → 换 USB 口 → 安装 CH34x 系列 USB-UART 驱动（EIM 安装完成页的「安装驱动程序」，或微雪官网 CH34x 驱动）→ 换另一台电脑排除端口故障。
- 若设备管理器里端口一闪一闪、板子反复复位，或烧录卡在 `Connecting`：按住 `BOOT` 键插上 USB（或按住 `BOOT` 再点 `RESET`，先松 `RESET` 再松 `BOOT`），强制进入下载模式，这是微雪 FAQ 给出的官方解法。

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

1. **点亮 LED**：已建好最小工程 `board/button_led/`。这块板子没有独立的用户 LED，按微雪官方示例 `03_lvgl_brightness/main/main.c`，用 **LCD 背光 GPIO1（高电平点亮）**当「灯」；**必须用 LEDC PWM 驱动**（10kHz、10-bit，duty 1023/0 切换），不要只靠 `gpio_set_level`；板子上那两个常亮小灯是电源/充电指示灯，不受程序控制（坑 #6）。上电先慢闪 3 次，再自动每 2 秒亮灭 4 次便于确认。
2. **按键控制 + 消抖**：BOOT 按键为 **GPIO0，低电平有效**（官方示例 `.gpio_num = 0, .active_level = 0`）。**实物位置：板子背面 USB-C 口右侧标 `BOOT` 的小键；左侧标 `RST` 的是复位键，别按**（见坑 #5）。工程直接复用 `c-basics/button_led_state_machine/button.c`，只替换两处输入：
   - `raw_pressed` ← `gpio_get_level(GPIO_NUM_0) == 0`；
   - `now_ms` ← `(uint32_t)(esp_timer_get_time() / 1000ULL)`。
   - 不要在中断里阻塞延时消抖。
3. **串口打印状态变化**：每次有效按下打印时间戳与背光状态；工程还保留电平变化实时打印（`BOOT level changed -> 0/1`）与 5 秒心跳，便于区分「没按到」和「代码问题」。验证日志已存 `logs/button_led_press.log`。

在 PowerShell 中运行（工程已自带 `sdkconfig.defaults`，固定 `esp32s3` + 16MB Flash）：

```powershell
cd F:\VScode\deepwork\embedded-plan\board\button_led
. "C:\Espressif\tools\Microsoft.v5.5.2.PowerShell_profile.ps1"
idf.py -p COM5 flash monitor
```

观察：屏幕上电慢闪 3 次 → 之后每按一次 BOOT，背光切换亮/灭，串口打印 `BOOT pressed at ... ms -> backlight ON/OFF`。

> 参考《嵌入式学习规划》阶段 0「上板顺序」：官方示例 → 点亮 LED → 按键控制 LED（先轮询，再消抖）→ 串口打印状态。若板子还没到货，先在 PC 上读 ESP-IDF 官方 GPIO / FreeRTOS 文档，不要改学新语言或再买第二块板。

## 官方一手资料（2026-12-28 核对）

- 文档总入口：<https://docs.waveshare.net/ESP32-S3-LCD-2/>
- 原理图与示例下载：<https://docs.waveshare.net/ESP32-S3-LCD-2/Resources-And-Documents/>
  - V1 原理图：<https://www.waveshare.net/w/upload/6/65/ESP32-S3-Touch-LCD-2-SchDoc.pdf>
  - V2 原理图：<https://www.waveshare.net/w/upload/d/d6/ESP32-S3-Touch-LCD-2_V2.pdf>
  - 示例程序包（国内）：<https://files.waveshare.net/wiki/ESP32-S3-LCD-2/ESP32-S3-LCD-2-Demo.zip>
  - 示例仓库：<https://gitee.com/waveshare/ESP32-S3-LCD-2> / <https://github.com/waveshareteam/ESP32-S3-LCD-2>
- ESP-IDF 章节：<https://docs.waveshare.net/ESP32-S3-LCD-2/ESP-IDF/>（要求 ESP-IDF ≥ V5.5.0；示例 01_sd_card_test、02_lvgl_example、03_lvgl_qmi8658、04_lvgl_camera 等）
- FAQ：<https://docs.waveshare.net/ESP32-S3-LCD-2/FAQ/>（BOOT 下载模式、反复复位、V1/V2 区别）

注意：微雪的 ESP32-S3-LCD-2 与 ESP32-S3-Touch-LCD-2 共用 PCB，丝印可能带 `Touch` 字样，属正常现象；先确认自己手中板子是 V1 还是 V2，再对照对应原理图查引脚。

## 步骤 5｜W1 验收清单

- [x] 开发板运行官方 `hello_world`，`logs/hello_world_boot.log` 已保存。
- [x] 点亮「LED」（LCD 背光 GPIO1），上电慢闪 3 次；按 BOOT 切换背光状态并加 20ms 消抖。
- [x] 串口打印每次状态变化，日志已保存（`logs/button_led.log`、`logs/button_led_press.log`，含两次 `BOOT pressed ... -> backlight ON/OFF`）。
- [ ] 录制 30 秒演示视频，README 写清接线与运行命令。
- [x] `docs/pitfalls.md` 记录至少 3 个坑（现已记录 5 个，现象 + 根因齐全）。
- [ ] `docs/weekly-time-log.md` 填好 W1 每日实际小时与产物（实际小时待本人填写）。
- [ ] 10 分钟 AI 面试官自测：指针加减、数组与指针的区别、为什么中断共享的标志要加 `volatile`、轮询和中断的取舍；答不上的回查官方文档。
- [ ] 立一个周 commit，把以上材料推到 `origin`。

**过关标准**：合上 AI 和教程，能口头解释上面 4 个概念；说不清就留一周补基础，不要急着进项目 1。
