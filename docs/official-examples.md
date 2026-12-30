# 微雪官方 ESP-IDF 示例：运行记录

> 阶段 0 / W1 剩余项：确认屏幕、六轴传感器、摄像头等板载外设可用。
> 官方要求 **ESP-IDF ≥ V5.5.0**，本机 v5.5.2 匹配。

## 资料来源

- 官方示例包：[ESP32-S3-LCD-2-Demo.zip](https://files.waveshare.net/wiki/ESP32-S3-LCD-2/ESP32-S3-LCD-2-Demo.zip)（69MB，含 `ESP-IDF/`、`Arduino/`、`Firmware/`）
- 官方 ESP-IDF 文档：<https://docs.waveshare.net/ESP32-S3-LCD-2/ESP-IDF/>
- 示例包内目录与网页编号略有错位，以实际目录名为准：

| 示例包目录 | 网页文档名称 | 作用 | 状态 |
|---|---|---|---|
| `01_sd_card_test` | `01_sd_card_test` | SD 卡读写（需插卡） | 未跑 |
| `02_lvgl_qmi8658` | `03_lvgl_qmi8658` | **LVGL 显示 + QMI8658 六轴数据** | ✅ 已跑通（2026-12-29） |
| `03_lvgl_brightness` | `06_lvgl_brightness` | 亮度滑块控制背光 | 未跑 |
| `04_lvgl_battery` | `05_lvgl_battery` | 电池电压 / ADC（需接电池） | 未跑 |
| `05_lvgl_camera` | `04_lvgl_camera` | 摄像头画面显示（需 Micro SD 卡） | 留到 P3 阶段 |
| `06_lvgl_example` | `02_lvgl_example` | LVGL widgets 演示 | 未跑 |

## 已跑通：`02_lvgl_qmi8658`

### 关键引脚（摘自官方 `main/main.c` 与 `main/bsp_qmi8658.c`）

| 外设 | 引脚 / 参数 |
|---|---|
| LCD SPI | SCLK=39、MOSI=38、MISO=40、DC=42、CS=45、RST=-1（不用复位脚） |
| LCD 规格 | ST7789，240×320，SPI 80MHz |
| LCD 背光 | GPIO1，LEDC PWM 10kHz / 10-bit，duty 1024 = 80% 亮度 |
| QMI8658 I2C | I2C0，SDA=48、SCL=47，内部上拉 |
| BOOT 按键 | GPIO0，低电平有效（USB-C 口右侧小键） |

> 背光控制方式与自建工程 `board/button_led` 完全一致（LEDC PWM，10-bit 满量程 1023），印证了坑 #6 的修复方向正确。

### 运行效果

- 屏幕点亮并显示 LVGL 界面，100ms 定时器周期读取 QMI8658 加速度/陀螺仪数据并刷新；
- 串口启动日志保存在 `logs/official_lvgl_qmi8658.log`，关键行：
  ```text
  I (43) boot.esp32s3: SPI Flash Size : 16MB
  I (830) lvgl_example: Install ST7789 panel driver
  I (950) bsp_qmi8658: Initialize I2C
  I (950) bsp_qmi8658: Find QMI8658
  I (960) lvgl_example: LCD brightness set to 80%
  ```
- 15 秒运行无报错、无看门狗；内存显示 8MB PSRAM 已加入堆分配器。

### 本机复现步骤（PowerShell）

```powershell
# 1. 示例包中 ESP-IDF/02_lvgl_qmi8658/ 已解压到本机如下目录
# 2. 激活环境并关闭编译加速器
. "C:\Espressif\tools\Microsoft.v5.5.2.PowerShell_profile.ps1"
$env:IDF_CCACHE_ENABLE = "0"
cd "F:\VScode\deepwork\.workbuddy\tmp\demo\02_lvgl_qmi8658"
idf.py reconfigure

# 3. 本机 32 核但内存紧张，用 4 路并发编译，避免 gcc 内部崩溃
ninja -C build -j 4
```

> **关于 `cd` 的占位符**：文档里 `<...>` 表示「请替换成你自己的真实路径」，不能原样敲进 PowerShell，否则 `<` 会被当成重定向运算符报「"&lt;" 运算符是为将来使用而保留的」。
> 如果 `cd` 没成功，提示符会一直停在 `C:\Users\洪`，此时 `idf.py` 报 `CMakeLists.txt not found in project directory`，`ninja` 报 `fatal: chdir to 'build' - No such file or directory`——这两个报错都只是「站错目录」，不是代码问题。
> 自检方法：看提示符里的路径是不是工程目录，或执行 `dir CMakeLists.txt` 能看到文件再往下跑。

烧录参数（示例 `build/flash_args`）：

```powershell
esptool.py --chip esp32s3 -p COM5 --baud 460800 --before default_reset --after hard_reset write_flash -z --flash_mode dio --flash_freq 80m --flash_size 16MB 0x0 build/bootloader/bootloader.bin 0x10000 build/lvgl_example.bin 0x8000 build/partition_table/partition-table.bin
```

> `idf.py reconfigure` 会自动通过 ESP-IDF Component Manager 下载 `lvgl/lvgl 8.4.0` 到 `managed_components/`（需联网）。
> 官方 `sdkconfig.defaults` 由 ESP-IDF 5.1.4 生成，在 5.5.2 下会打印一批「symbol was replaced / unknown kconfig symbol」警告，属于版本升级带来的旧键名迁移提示，不影响编译运行。

## 摄像头示例说明

`05_lvgl_camera` 按官方文档需要**先把 Micro SD 卡插入卡槽**，且摄像头驱动与 LVGL 图像显示较复杂，属于阶段 3（P3 端侧视觉）的内容。等进入 P3 时再单独跑通并记录单帧延迟和尺寸，不在 W1 强行推进。
