# 系统服务任务与用户初始进程

微内核架构下，系统服务作为独立 Ring 1 进程运行，通过同步消息（`send_recv`）通信：

* `sys/sys.c`：`TASK_SYS`，处理 `GET_TICKS`、`GET_PID` 以及基于最小堆 + 时钟中断 `HARD_INT` 唤醒的事件驱动 `PSLEEP`。
* `tty/tty.c`：`TASK_TTY`，驱动键盘输入解析与多控制台输出，并提供内核级 `sys_printk`。
* `driver/hddriver.c`：`TASK_HD`，硬盘驱动主循环，调用 `int/hd.c` 完成分区解析与 LBA28 扇区读写。
* `driver/floppydriver.c`：`TASK_FLOPPY`，软盘驱动主循环。
* `fs/fs.c`：`TASK_FS`，抽象文件系统层（VFS），管理文件描述符、`inode` 引用计数以及 `fork`/`exit` 句柄同步。
* `fs/tortoise.c`：自研 TortoiseFS 实现（首次启动自动格式化，后续启动保留持久化数据）。
* `fs/fat12.c`：FAT12 文件系统适配层。
* `mm/mm.c`：`TASK_MM`，管理进程内存分配（`PROCS_BASE = 0xA00000`）与 `fork`/`exit`/`wait` 生命周期。
* `init.c`：Ring 3 用户根进程 `INIT`（正常模式进入交互提示符 `$`，开启 `-D_WITH_TEST_` 时运行全套内核自测）。
