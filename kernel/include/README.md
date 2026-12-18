# 内核与用户库头文件

* `type.h`：基础类型、IPC 消息结构与消息类型枚举（引入 freestanding `<stdarg.h>`）。
* `elf.h`：独立 ELF32 结构体定义（消除对 Linux 宿主机 `<elf.h>` 的依赖）。
* `concurrent.h`：`sleep()` 接口声明。
* `stdio.h` / `string.h` / `stat.h` / `syscall.h` / `assert.h` / `fork.h` / `exit.h` / `wait.h` / `getpid.h` / `mount.h` / `tar.h`：用户态与内核共享 API 声明。
* `sys/`：内核内部头文件（保护模式描述符、中断、时钟、进程、控制台、设备驱动、文件系统、睡眠队列等）。
* `common/`：通用数据结构头文件。
