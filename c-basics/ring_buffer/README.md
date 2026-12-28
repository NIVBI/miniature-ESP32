# 环形缓冲区（PC C 练习）

固定容量为 8。数据存储在结构体自己的数组里，不使用 `malloc`，适合后续移植到 MCU。

## 设计

- `head`：下一次写入的位置。
- `tail`：下一次读取的位置。
- `count`：当前元素个数；用它区分“空”和“满”，不浪费槽位。
- `push` 从 `head` 写入，`pop` 从 `tail` 读取；两个下标到达末尾都回到 0。
- 空缓冲区 `pop`、满缓冲区 `push` 都返回 `false`，并且不改变已有内容或输出参数。

## 编译和测试（Windows，使用本机已有的 MSVC）

在 `ring_buffer` 文件夹打开 PowerShell：

```powershell
cmd /c build_msvc.bat
```

看到 `PASS: ... checks` 即通过。测试覆盖了初始化、FIFO 顺序、满/空边界、回绕和非法参数。

## 如果以后使用 GCC

```powershell
gcc -std=c11 -Wall -Wextra -Wpedantic -Werror -I. ring_buffer.c tests/test_ring_buffer.c -o ring_buffer_test.exe
.\ring_buffer_test.exe
```

## 自测问题

1. 为什么不能只用 `head == tail` 同时表示空和满？
2. 在容量为 8 的缓冲区里，连续 push 1~8、pop 三个、push 9~11 后，下一个被 pop 的数是多少？
3. 如果把容量改成非 2 的幂，现在的下标回绕代码为什么仍然正确？
