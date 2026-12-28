# 按键消抖 + LED 状态机（PC C 练习）

目标：不依赖 ESP-IDF，在 PC 上用纯 C 实现“带机械抖动的按键每按一次，LED 只切换一次”。

## 文件

- `button.h` / `button.c`：非阻塞按键消抖。输入“当前原始电平和时间戳”，输出是否发生了一次有效按下。
- `led.h` / `led.c`：LED 的两个状态 `LED_OFF` / `LED_ON`，以及 `led_toggle`。
- `main.c`：模拟按键波形，把原始电平逐毫秒喂给消抖器；每收到一次有效按下就切换 LED。
- `tests/test_button_led.c`：边界测试，包括抖动、毛刺、长按、LED 切换和计数器回绕。

## 编译和测试（Windows，使用本机已有的 MSVC）

在仓库根目录打开 PowerShell：

```powershell
cd c-basics\button_led_state_machine
cmd /c build_msvc.bat
```

先运行测试，再运行 PC 模拟演示。最近一次结果：

```text
PASS: 75 checks
```

## 消抖状态机怎么工作

`button_t` 保存三样东西：应用看到的稳定状态 `stable_pressed`、正在计时的候选状态 `candidate_pressed`、候选状态开始的时间 `candidate_since_ms`。

主循环每次调用 `button_update(&button, raw_pressed, now_ms)`，不会阻塞等待：

1. 原始电平与候选状态不同：把新电平记为候选，重新开始计时，返回 `false`。机械抖动就是不断触发这一步。
2. 原始电平保持候选状态，但稳定时间不足 `BUTTON_DEBOUNCE_MS`（20 ms）：返回 `false`，继续等。
3. 稳定满 20 ms 且候选状态与稳定状态不同：把候选状态提交为新的稳定状态。
4. 只有“松开 → 按下”这一次提交返回 `true`；稳定松开和按住不放都返回 `false`。

所以主循环可以写成：

```c
if (button_update(&button, raw_pressed, now_ms)) {
    led_toggle(&led);
}
```

时间比较用的是 `(uint32_t)(now_ms - candidate_since_ms) < BUTTON_DEBOUNCE_MS`。无符号减法能让毫秒计数器从 `UINT32_MAX` 回到 0 时仍然算对，不要写成 `now_ms >= candidate_since_ms + BUTTON_DEBOUNCE_MS`，那会在回绕时出错。

## PC 模拟演示看什么

`main.c` 里的原始波形是手写的，1 ms 一个采样点，不读取真实 GPIO：

- 100 ms 开始按下，原始电平在 100~104 ms 抖动，直到 124 ms 才被接受为一次有效按下，LED 从 `OFF` 变为 `ON`。
- 130~134 ms 的短暂低电平毛刺没有让按键被判定为松开。
- 400 ms 开始松开，424 ms 才被接受；松开不切换 LED。
- 624 ms 接受第二次有效按下，LED 从 `ON` 变为 `OFF`。
- 800~808 ms 是一个独立的短按毛刺，被忽略，LED 不变。

如果想把演示改成“按三次循环 ON → OFF → ON”，可以在 `main.c` 里再加一段原始波形。

## 以后上板时要改哪里

这个练习把硬件输入抽象成了 `raw_pressed` 和 `now_ms`。上 ESP32-S3 时要替换的只有这两项：

- `raw_pressed`：读取按键 GPIO 电平。板上按键可能是低电平有效，此时传入 `gpio_get_level(pin) == 0`。BOOT 按键的具体引脚以板卡原理图为准。
- `now_ms`：来自周期采样（例如 1 ms 的定时器回调或任务）的单调毫秒时间戳。
- 把 `led_toggle` 中的 `led.state` 换成真正驱动 LED GPIO 的代码；真实 LED 的亮灭电平同样以原理图为准。
- 不要在中断里阻塞延时消抖；把采样放到周期任务/定时器里，或让中断只记录时间戳。

## 自测问题

1. 为什么消抖不能用 `delay_ms(20)`？它和“等待采样时按键仍可响应”的要求有什么关系？
2. 如果用户一直按住按键，`button_update` 会返回几次 `true`？为什么？
3. 把 `BUTTON_DEBOUNCE_MS` 从 20 改成 30 后，哪些测试会失败？分别对应现实中的什么情况？
4. 原始电平在 19 ms 时变回原状态，计时器为什么要重新开始？
5. 为什么 `(uint32_t)(now_ms - candidate_since_ms)` 能正确处理计数器从 `UINT32_MAX` 回到 0？
