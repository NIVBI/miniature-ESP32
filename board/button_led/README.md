# 板载点灯 + 按键消抖（阶段 0 第一个板上实验）

## 它做什么

1. 上电后，屏幕背光慢闪 3 次（每次亮 0.5 秒、灭 0.5 秒），证明 GPIO 输出正常。
2. 之后每按一次板上的 **BOOT** 按键，屏幕背光切换亮/灭，串口同时打印一行状态和时间戳。
3. 快速抖动或长按都不会导致反复切换（20 ms 消抖）。

这块板子没有单独给用户控制的小 LED，所以用 **LCD 背光**当「灯」，不用接任何杜邦线就能看到结果。

> **别看错对象**：板子上那两个一直亮着的小灯是电源/充电类板载指示灯，接在电源电路上，程序控制不了。要看的是**整块 LCD 屏幕**整体变亮 / 变暗（见坑 #6）。

上电后先慢闪 3 次，再自动每 2 秒亮/灭 4 次（方便直接确认背光受控），之后进入按键切换模式；每次切换都会打印 `GPIO1 level=1/0` 作为硬件电平证据。

## 引脚怎么来的（官方一手资料）

来自微雪官方示例 `03_lvgl_brightness/main/main.c`：

| 用途 | 引脚 | 有效电平 |
|---|---|---|
| BOOT 按键 | GPIO0 | 低电平（按下时读到 0） |
| LCD 背光 | GPIO1 | 高电平点亮 |

**实物位置**：板子背面 USB-C 口**右侧**标 `BOOT` 的小键；**左侧**标 `RST` 的是复位键，按它只会重启板子（见 `docs/pitfalls.md` 坑 #5）。

官方示例还定义了后面项目要用的引脚：I2C SDA = GPIO48、SCL = GPIO47；LCD SPI：SCLK = 39、MOSI = 38、DC = 42、CS = 45。以后不要凭记忆写引脚，继续对照原理图与官方示例。

## 编译与运行（PowerShell，不是 CMD）

板子接在 COM5 上时，在仓库根目录执行：

```powershell
cd F:\VScode\deepwork\embedded-plan\board\button_led
. "C:\Espressif\tools\Microsoft.v5.5.2.PowerShell_profile.ps1"
idf.py -p COM5 flash monitor
```

退出监视器按 `Ctrl+]`。保存日志可用：

```powershell
& "C:\Espressif\tools\python\v5.5.2\venv\Scripts\python.exe" ..\..\tools\capture_serial.py COM5 20 ..\..\logs\button_led.log
```

`sdkconfig.defaults` 里已经设好 `CONFIG_ESPTOOLPY_FLASHSIZE_16MB=y`，所以这次启动不会再出现「2MB 镜像头」的警告。

程序还保留了调试输出：每 5 秒打印一次 `BOOT level=1`，电平一变化立刻打印 `BOOT level changed -> 0 (PRESSED)` / `-> 1 (RELEASED)`。如果按键没反应，看这两行就能区分是「没按到 BOOT」还是「代码逻辑问题」。

> 本机首次全量编译若卡住或报 `internal compiler error`（见坑 #3），先关 ccache 并用低并发编译：`$env:IDF_CCACHE_ENABLE="0"`，再 `ninja -C build -j 4`，最后用 `esptool.py` 按 `build/flash_args` 中的参数烧录。

## 和 PC 练习的关系

消抖代码直接复用了 `c-basics/button_led_state_machine/button.c`，没有重写一遍。上板只改了两处输入：

- `raw_pressed` ← `gpio_get_level(BOOT_PIN) == 0`（真实按键电平）
- `now_ms` ← `(uint32_t)(esp_timer_get_time() / 1000ULL)`（单调毫秒时钟）

主循环依旧是非阻塞的：每次采样后立刻 `vTaskDelay(1)`，不写 `vTaskDelay(20)` 之类的阻塞消抖。

## 自测问题

1. 为什么 BOOT 输入要开启内部上拉（`GPIO_PULLUP_ENABLE`）？不加上拉会怎样？
2. 为什么按键按下要判断 `gpio_get_level(BOOT_PIN) == 0`，而不是 `== 1`？
3. 如果把消抖改成「检测到按下后 `vTaskDelay(20)` 再读一次」，对后面的多任务项目有什么坏处？
