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
- **解决**：`idf.py menuconfig` → `Serial flasher config` → `Flash size` 改为 `16MB`，保存后 `idf.py -p COM5 flash monitor` 重新编译烧录；或直接设置 `ESPTOOLPY_FLASHSIZE=16MB` 并重新生成分区表。
- **防再犯**：拿到新板第一次上板就把「Flash / PSRAM 实际大小」与 `sdkconfig` 对齐，并把启动日志中的 `Detected size` 记进环境栏。

## 坑 #2｜待填写

- **现象**：
- **环境**：
- **假设**：
- **验证步骤**：
- **根因**：
- **解决**：
- **防再犯**：

## 坑 #3｜待填写

- **现象**：
- **环境**：
- **假设**：
- **验证步骤**：
- **根因**：
- **解决**：
- **防再犯**：

## 上电前自检（每次接线/换引脚/换示例前过一遍）

- [ ] GPIO 逻辑电平为 3.3V，没有把 5V 接到 GPIO；接线和插拔杜邦线前已断电。
- [ ] 按键/LED 引脚号与有效电平（高电平有效还是低电平有效）已对照微雪 ESP32-S3-LCD-2 的原理图与官方示例确认，没有照抄其他板子的引脚。
- [ ] USB-C 是**数据线**而不是只能充电的线。
- [ ] 摄像头排线没有带电插拔；摄像头接口线序已对照原理图。
- [ ] 只用 USB 供电，未碰市电、电机大电流或锂电池充放电。
- [ ] 记录了当前 ESP-IDF 版本（`idf.py --version`）和板卡型号，日志能追溯环境。
