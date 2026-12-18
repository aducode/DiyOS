# 虚拟机配置文件

* `bochsrc`：Bochs 虚拟机配置文件，已启用 `clock: sync=realtime, time0=local` 修复 8253 PIT 虚拟时钟与现实时间不同步的问题（Issue #1），并支持将 COM1 串口日志写入 `serial.log`。
* 推荐日常开发优先使用 `make run`（QEMU），需要 Bochs 内置调试器时执行 `make run-bochs`（Makefile 会自动检测 macOS/Linux 下的 BIOS 路径）。
