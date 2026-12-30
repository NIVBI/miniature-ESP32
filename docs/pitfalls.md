# 踩坑记录

阶段 0 要求：**至少记录 3 个坑**，每个写清楚「现象」和「根因」。记录的价值不在于“我遇到了问题”，而在于下次能用同样的线索快速定位。

## 记录模板

```markdown
### 坑 #N｜YYYY-MM-DD｜阶段 X｜一句话标题

- **现象**：具体看到什么（串口输出、编译报错、板子表现），尽量贴原始日志。
- **环境**：板型、ESP-IDF 版本、COM 口、接线方式。
- **假设**：当时认为可能的原因（按可能性排序）。
- **验证步骤**：每个假设如何用一个最小实验区分。
- **根因**：最后确认的原因，写清为什么会导致该现象。
- **解决**：实际改动（commit / 文件 / 命令）。
- **防再犯**：以后怎么避免，或加进哪份检查清单。
```

## 坑 #1｜2026-12-28｜阶段 0｜Flash 实际 16MB，但镜像头写的是 2MB

- **现象**：`idf.py -p COM5 flash monitor` 后，串口启动日志出现：
  `W (226) spi_flash: Detected size(16384k) larger than the size in the binary image header(2048k). Using the size in the binary image header.`
  并且 `Hello world!` 打印的 Flash 大小是 `2MB external flash`，而微雪 ESP32-S3-LCD-2-C 规格是 16MB Flash。
- **环境**：ESP32-S3 (QFN56) rev v0.2，8MB PSRAM，ESP-IDF v5.5.2，`hello_world` 默认 `sdkconfig`，USB-Serial/JTAG（COM5）。
- **假设**：(1) 板子 Flash 焊错/只有 2MB；(2) 分区表把 Flash 限制为 2MB；(3) 编译时的 Flash size 配置还是官方模板默认值。
- **验证步骤**：看 esptool 烧录日志与启动日志里的 `Detected size(16384k)` → 说明硬件确实是 16MB；再查 `sdkconfig` 中的 `ESPTOOLPY_FLASHSIZE` 与 `menuconfig` 的 Flash size → 为 2MB，确认不是硬件问题。
- **根因**：`hello_world` 自带 `sdkconfig` 的默认 Flash size 为 2MB，镜像头按 2MB 生成； bootloader 检测到真实 16MB 后按镜像头保守处理。现阶段不影响 `hello_world`，但后续端侧 AI 模型、大分区会不够用。
- **解决**：在新工程 `board/button_led/sdkconfig.defaults` 中写入 `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`，已生效；旧 `hello_world` 可用 `idf.py menuconfig` → `Serial flasher config` → `Flash size` 改为 `16MB` 后重编烧录。
- **防再犯**：每个新工程都从 `sdkconfig.defaults` 固定芯片型号和 Flash 大小，并把启动日志中的 `Detected size` 记进环境栏。

## 坑 #2｜2026-12-28｜阶段 0｜新建 ESP-IDF 工程默认目标芯片是 esp32，不是 esp32s3

- **现象**：在 `board/button_led` 第一次运行 `idf.py flash`，CMake 输出 `-- IDF_TARGET not set, using default target: esp32`，开始调用 `xtensa-esp32-elf-gcc`，而板子是 ESP32-S3。
- **环境**：ESP-IDF v5.5.2，新建工程未带 `sdkconfig.defaults`。
- **假设**：(1) 工具链装错；(2) 工程没有指定目标芯片；(3) `eim_config.toml` 的 target 设置没生效。
- **验证步骤**：看 `idf.py` 的 `IDF_TARGET` 提示与编译器路径（`xtensa-esp32-elf-gcc` vs `xtensa-esp32s3-elf-gcc`），再检查工程内是否有 `CONFIG_IDF_TARGET` → 确认是工程级配置缺失，`eim_config.toml` 只影响安装不影响单个工程。
- **根因**：ESP-IDF 的工程目标由工程自己的 `sdkconfig` / `sdkconfig.defaults` 决定，不自动继承安装器设置。
- **解决**：在 `board/button_led/sdkconfig.defaults` 中加入 `CONFIG_IDF_TARGET="esp32s3"`；重新配置后 CMake 正确输出 `guessed 'esp32s3' from sdkconfig.defaults` 并使用 `xtensa-esp32s3-elf-gcc`。若工程已经编译过，需 `idf.py set-target esp32s3` 切换。
- **防再犯**：以后每建一个新 ESP-IDF 工程，第一件事就是放 `sdkconfig.defaults`，写清 `CONFIG_IDF_TARGET` 与 `CONFIG_ESPTOOLPY_FLASHSIZE_16MB`。

## 坑 #3｜2026-12-28｜阶段 0｜首次全量编译卡死，随后编译器在优化阶段段错误

- **现象**：`idf.py -p COM5 flash monitor` 停在 `-- Build files have been written to: ...` 不再前进；进程列表中出现 30+ 个 `ccache.exe`，8 分钟几乎不消耗 CPU，也没有 `.bin` 生成。关闭 ccache 重编后，进展到 `[992/1073]` 时官方文件 `esp_lcd/rgb/esp_lcd_panel_rgb.c` 报 `internal compiler error: Segmentation fault`（`during RTL pass: ira`），`ninja: build stopped: subcommand failed`。
- **环境**：Windows，32 逻辑核心 / 16GB RAM（当时仅剩 2.3GB 可用），ESP-IDF v5.5.2，xtensa-esp-elf-gcc 14.2.0，默认 `ccache` 开启、ninja 默认满核并发。
- **假设**：(1) 代码语法错误；(2) ccache 首次建缓存死锁；(3) 内存不足导致并发的 gcc 进程崩溃。
- **验证步骤**：`Get-Process` 查到 34 个 `ccache` 进程且 CPU 增长近乎停滞、无 `gcc` 子进程；`Get-CimInstance Win32_OperatingSystem` 查到可用内存仅 2.3GB；关闭 ccache 后仍出现 gcc ICE，但用 `ninja -j 4` 限制并发后 1073 个目标一次性全部编过。
- **根因**：机器核心多而可用内存少，默认满核并发（32 路）同时启动大量编译器/缓存进程，一是 ccache 锁竞争卡死，二是 gcc 在寄存器分配阶段内存不足而自身段错误。与工程代码无关。
- **解决**：`$env:IDF_CCACHE_ENABLE="0"`（或 `idf.py --no-ccache`），并用 `ninja -C build -j 4` 低并发编译；`board/button_led/build/button_led.bin` 成功生成（约 194KB）。低并发下后续改代码只需重编少量目标，一两秒完成。
- **防再犯**：本机每次首次全量编译都先关 ccache；若 `idf.py` 编译卡住或出现 `internal compiler error`，先看可用内存与进程数，直接用 `ninja -C build -j 4` 编译，再单独烧录，不要急着改业务代码。2026-12-30 该坑在 `button_irq` 复发：`idf.py flash` 会触发全量重编并默认满并发，即使当前窗口设过 `$env:IDF_CCACHE_ENABLE="0"`，一旦重新配置仍可能把 ccache 开回来。已在 `board/button_irq/CMakeLists.txt` 中固定 `set(CCACHE_ENABLE OFF)`，从工程层面彻底关闭；新工程建议照抄这一行。

## 坑 #4｜2026-12-28｜阶段 0｜`pdMS_TO_TICKS(1)` 在 100Hz 下为 0，饿死 IDLE0 触发任务看门狗

- **现象**：`button_led` 烧录后启动日志出现 `I (3256) button_led: boot blink done; press BOOT to toggle backlight`，背光慢闪 3 次正常；但 5 秒后打印 `E (8246) task_wdt: Task watchdog got triggered. ... - IDLE0 (CPU 0)` 并输出 backtrace。
- **环境**：ESP32-S3，ESP-IDF v5.5.2，默认 `CONFIG_FREERTOS_HZ=100`，`board/button_led/main/button_led_main.c`。
- **假设**：(1) 按键消抖逻辑阻塞；(2) BOOT 引脚配置冲突；(3) 主循环没有让出 CPU。
- **验证步骤**：慢闪阶段 `vTaskDelay(pdMS_TO_TICKS(500))` = 50 ticks 正常，说明延时 API 可用；看门狗报的是 `IDLE0` 未喂狗、CPU0 上一直运行 `main` → 检查主循环 `vTaskDelay(pdMS_TO_TICKS(1))`，在 100Hz 下 `(1*100)/1000 = 0`，等价于 `vTaskDelay(0)`。
- **根因**：`pdMS_TO_TICKS()` 做整数除法，小于 1 个 tick 的毫秒数会被截断为 0；`vTaskDelay(0)` 不阻塞也不让出 CPU，主循环变成忙等，IDLE0 永远得不到调度，5 秒后看门狗触发。
- **解决**：主循环改为 `vTaskDelay(1)`（至少让出 1 个 tick = 10ms），并在代码里注释原因；重新编译烧录后连续 12 秒串口日志无看门狗报错。
- **防再犯**：FreeRTOS 里短延时一律用 `vTaskDelay(1)` 保底，或用 `pdMS_TO_TICKS()` 前先确认 `CONFIG_FREERTOS_HZ`；按键采样 10ms 对 20ms 消抖已足够，不要用 `vTaskDelay(0)` 做空转。

## 坑 #5｜2026-12-28｜阶段 0｜按 BOOT 没反应：按到了 RST 或没真正拉低 GPIO0

- **现象**：`button_led` 已烧录、`boot blink done; press BOOT to toggle backlight` 正常打印，但连续几轮按按键后屏幕背光不切换、串口也无 `BOOT pressed`。加上每秒心跳后，90 秒内持续输出 `BOOT level=1 (1=released, 0=pressed)`，一次都没出现 `0`。
- **环境**：ESP32-S3-LCD-2-C（背面 USB-C 口两侧各有按键），ESP-IDF v5.5.2，COM5，`board/button_led`。
- **假设**：(1) 程序读错引脚；(2) 按键消抖把短按吃掉；(3) 按的不是 GPIO0 对应的 BOOT 键；(4) 按键硬件损坏。
- **验证步骤**：① 对照官方示例 `03_lvgl_brightness/main/main.c` 确认 `.gpio_num = 0, .active_level = 0`，背光 `EXAMPLE_PIN_NUM_BK_LIGHT = 1`，排除引脚写错；② 对照官方接口图 `ESP32-S3-LCD-2-details-inter.jpg`，USB-C 口左侧为 `RST`、右侧为 `BOOT`；③ 把心跳改为「电平一变化就立刻打印」，避免短按落在采样间隔里。
- **根因**：按下的是左侧 `RST`（复位键）或没有真正按到右侧 `BOOT`，GPIO0 始终为高电平 1，程序自然认为「没按」。RST 只会让板子重启，不会触发按键逻辑。
- **解决**：按 USB-C 口右侧标 `BOOT` 的小键；在 `button_led_main.c` 保留电平变化实时打印（`BOOT level changed -> 0 (PRESSED)` / `-> 1 (RELEASED)`）与 5 秒常态心跳。日志 `logs/button_led_press.log` 中出现两次完整按下/松开与 `BOOT pressed at 76274 ms -> backlight ON`、`77434 ms -> backlight OFF`，W1 核心验收通过。
- **防再犯**：遇到「按键没反应」先加一句引脚电平打印，用「电平有没有变 0」把「硬件/按键没按对」和「代码逻辑问题」分开，再去看原理图和实物丝印；区分板上的 `RST` 与 `BOOT`。

## 坑 #6｜2026-12-28｜阶段 0｜把板载常亮指示灯当成可控 LED；GPIO1 读回电平恒 0 的假象

- **现象**：`button_led` 按键逻辑已验证通过，但用户观察「两个小灯光一直没有一亮一灭，始终常亮」；程序加 `gpio_get_level(BL_PIN)` 打印后，无论输出 0 还是 1，读回恒为 `0`。
- **环境**：ESP32-S3-LCD-2-C，ESP-IDF v5.5.2，`board/button_led`，COM5。
- **假设**：(1) 背光引脚不是 GPIO1；(2) 背光有效电平为低；(3) 直接 `gpio_set_level` 无法驱动背光；(4) 看的是板载常亮指示灯而非屏幕背光；(5) `gpio_get_level` 因未开启输入使能而读不到真实电平。
- **验证步骤**：① 对照 V1/V2 原理图确认 `NLIO1` ↔ `NLLCD0BL`（V1 第 1199 行、V2 第 1458 行附近），GPIO1 确为 LCD 背光；② 对照官方示例 `03_lvgl_brightness/main/main.c`，背光用 **LEDC PWM**（10kHz、10-bit、duty 1023=全亮、0=全灭）驱动，而非简单 GPIO 高低；③ 把 `bl_cfg.mode` 从 `GPIO_MODE_OUTPUT` 改为 `GPIO_MODE_INPUT_OUTPUT`，并改用 LEDC 驱动 + 切换后 `vTaskDelay(1)` 等 PWM 稳定再读回；④ 上电自动每 2 秒亮/灭演示，日志出现 `AUTO backlight ON (GPIO1 level=1)` / `OFF (level=0)` 交替。
- **根因**：两件事叠加——(a) 板子上那两个一直亮着的小灯是电源/充电类板载指示灯，接在电源电路上，不由 MCU 控制；程序实际控制的是**整块 LCD 屏幕的背光**；(b) GPIO 只配 `GPIO_MODE_OUTPUT` 时输入通路未使能，`gpio_get_level()` 恒返回 0，且 LEDC 切换瞬间读回的是上一拍旧电平，造成「输出没变化」的假象。
- **解决**：`board/button_led` 改用官方 LEDC PWM 方式控制背光，`bl_cfg.mode = GPIO_MODE_INPUT_OUTPUT`，读回前 `vTaskDelay(1)`；新增上电 11 秒自动演示（慢闪 3 次 + 每 2 秒亮灭 4 次），日志 `logs/button_led_auto_demo.log` 验证 `GPIO1 level` 与 ON/OFF 完全一致。
- **防再犯**：这块板子没有独立用户 LED，别把常亮指示灯当输出对象；调试 GPIO 电平时要用 `GPIO_MODE_INPUT_OUTPUT` 并在输出稳定后再读；背光等需要亮度调节的外设直接对齐官方示例的 LEDC 驱动方式。

## 上电前自检（每次接线/换引脚/换示例前过一遍）

- [ ] GPIO 逻辑电平为 3.3V，没有把 5V 接到 GPIO；接线和插拔杜邦线前已断电。
- [ ] 按键/LED 引脚号与有效电平（高电平有效还是低电平有效）已对照微雪 ESP32-S3-LCD-2 的原理图与官方示例确认，没有照抄其他板子的引脚。
- [ ] USB-C 是**数据线**而不是只能充电的线。
- [ ] 摄像头排线没有带电插拔；摄像头接口线序已对照原理图。
- [ ] 只用 USB 供电，未碰市电、电机大电流或锂电池充放电。
- [ ] 记录了当前 ESP-IDF 版本（`idf.py --version`）和板卡型号，日志能追溯环境。
