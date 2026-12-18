# 异常与硬件中断处理

* `interrupt.c`：CPU 异常处理函数（输出到 VGA 并同步镜像至 COM1 串口）与默认 IRQ 处理函数。
* `clock.c`：8253/8254 PIT 100Hz（10ms）时钟初始化与 `clock_handler`（支持重入保护 `k_reenter != 0`、64 位 `ticks` 原子读以及事件驱动唤醒 `TASK_SYS`）。
* `console.c`：VGA 文本模式控制台（3 控制台、滚屏、光标控制）及 COM1（`0x3F8`）串口初始化与字符镜像。
* `keyboard.c`：PS/2 键盘中断、扫描码环形缓冲区与键位映射。
* `hd.c`：IDE 硬盘 IRQ14 中断、分区表读取与 LBA28 扇区读写。
* `floppy.c`：软盘控制器中断与操作（开发中）。

键盘扫描码参考：http://www.win.tue.nl/~aeb/linux/kbd/scancodes-1.html
