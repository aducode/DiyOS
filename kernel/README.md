# 操作系统内核代码

* `kernel.asm`：内核入口 `_start`、中断/异常汇编桩、硬件中断主/从 8259A 宏以及系统调用入口 `_sys_call`（Ring 0 关中断原子执行）。
* `kernel.ld`：32 位 ELF 链接脚本，固定 `_start` 入口位于 `0x0400`，分离 R/X 与 R/W 两个 `PT_LOAD` 段。
* `head.c`：初始化 COM1 串口、重设 GDT/IDT/8259A/TSS/LDT，拷贝 Boot 参数。
* `main.c`：初始化进程表、创建各任务 LDT（基于本地 `elf.h` 解析内核映射）、初始化 8253 时钟并启动调度。
* `global.c`：内核全局变量、系统调用表、任务表、设备驱动映射表、`fsbuf`（`0x600000`）等。
* `proc.c`：优先级时间片调度器、同步 IPC（`msg_send` / `msg_receive` / `sys_sendrec`）、`inform_int` 与 `waitfor`。
* `int/`：硬件中断与底层设备驱动。
* `task/`：微内核各系统服务进程与用户根进程 `INIT`。
* `lib/`：系统调用封装与基础 C 运行库（亦打包为 `app/diycrt.a`）。
* `common/`：通用数据结构（睡眠最小堆 `proc_queue` 等）。
* `include/`：内核与库头文件（含 freestanding `elf.h`）。
