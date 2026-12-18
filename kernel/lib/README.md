# 内核与用户态基础库

部分目标文件会通过 `make lib -C kernel` 归档为 `app/diycrt.a` 供用户态程序链接：

* `klib.asm`：端口 I/O、显存清屏/输出、中断开关及 `EFLAGS` 保存恢复（`_save_flags_cli` / `_restore_flags`）。
* `syscall.asm`：触发 `int 0x80` 的底层系统调用桩（`sendrec` / `printk0`）。
* `ipc.c`：IPC 封装 `send_recv` 与消息清零函数 `reset_msg`。
* `string.c`：`memcpy`、`memset`、`memcmp`、`strlen`、`strcpy`、`strcmp`、`itoa`。
* `stdio.c`：文件 I/O（`open`/`close`/`read`/`write`/`seek`/`tell`/`unlink`/`rename`）及基于 `<stdarg.h>` 的 `printf`/`fprintf`/`sprintf`/`vsprintf`（支持 `%d` `%x` `%o` `%b` `%c` `%s` `%%`）。
* `stat.c`：`stat`、`mkdir`、`rmdir`、`chdir`。
* `mount.c`：`mount`、`unmount`。
* `fork.c` / `exit.c` / `wait.c` / `getpid.c`：进程管理接口。
* `systicks.c`：`get_ticks()`（返回系统启动以来的毫秒数）。
* `concurrent.c`：`sleep(timeout)`（向 `TASK_SYS` 发送 `PSLEEP` 挂起指定毫秒）。
* `assert.c`：`printk`、`assert`、`panic`、`spin`。
* `tar.c`：简单 POSIX tar 解包工具。
