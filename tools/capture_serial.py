"""读取串口指定秒数并保存日志。

用法（在 ESP-IDF 的 Python 环境里运行）：
    python tools/capture_serial.py COM5 12 logs/hello_world_boot.log

参数：串口号、采集秒数、输出日志文件。默认波特率 115200（与 idf.py monitor 一致）。
"""

import sys
import time
import serial


def main() -> None:
    port = sys.argv[1] if len(sys.argv) > 1 else "COM5"
    seconds = float(sys.argv[2]) if len(sys.argv) > 2 else 12.0
    output = sys.argv[3] if len(sys.argv) > 3 else "logs/serial.log"

    chunks: list[bytes] = []
    with serial.Serial(port, 115200, timeout=0.2) as ser:
        ser.dtr = False
        ser.rts = False
        deadline = time.time() + seconds
        while time.time() < deadline:
            data = ser.read(4096)
            if data:
                chunks.append(data)

    text = b"".join(chunks).decode("utf-8", errors="replace")
    with open(output, "w", encoding="utf-8", newline="\n") as fp:
        fp.write(text)
    print(text, end="")


if __name__ == "__main__":
    main()
