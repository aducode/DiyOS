# DiyOS — 32 位 x86 微内核操作系统

参考《Orange'S：一个操作系统的实现》与《30 天自制操作系统》实现的 32 位 x86 微内核操作系统。

本项目已支持**跨平台编译与运行**（macOS Apple Silicon / Intel、Linux x86_64 / ARM64、Windows WSL2 及多架构 Docker），无需 `bximage`、`mount -o loop`（无需 `sudo` / `--privileged`）、`fdisk` 或 Linux 宿主机 `<elf.h>`。

---

## 一、使用文档

### 1. 环境准备

#### macOS（Apple Silicon M 系列 / Intel）
```bash
brew install nasm i686-elf-binutils i686-elf-gcc qemu
```
> 提示：如果只安装了 `nasm i686-elf-binutils qemu`，Makefile 会自动回退到 macOS 自带的 `clang --target=i386-elf` 编译内核。

#### Ubuntu / Debian（x86_64）
```bash
sudo apt update
sudo apt install -y build-essential nasm gcc-multilib qemu-system-x86 python3
```

#### Ubuntu / Debian（ARM64，如树莓派 / ARM 云主机）
```bash
sudo apt update
sudo apt install -y build-essential nasm gcc-i686-linux-gnu binutils-i686-linux-gnu qemu-system-x86 python3
```

#### Windows
- **方式 A（推荐）**：安装 WSL2（Ubuntu），按上方 Ubuntu 命令安装依赖；
- **方式 B**：使用下方 Docker 方式。

---

### 2. 常用命令速查

| 命令 | 作用 |
|---|---|
| `make build` | 编译 `boot.bin`、`loader.bin`、`kernel.bin`，自动生成 FAT12 软盘 `a.img` 与 80MB MBR 硬盘 `80m.img`（若 `80m.img` 已存在则保留数据） |
| `make run` | 编译并在 **QEMU** 中启动（弹出图形窗口，同时将 COM1 串口日志镜像到当前终端） |
| `make test` | 重新编译带 `-D_WITH_TEST_` 的测试内核、生成全新磁盘，在无头 QEMU 中自动运行全套内核测试并校验 `sleep` 真实挂钟耗时 |
| `make debug-qemu` | 以暂停模式启动 QEMU 并开启 GDB 远程调试桩（`tcp::1234`） |
| `make run-bochs` | 使用 Bochs 启动（已配置 `clock: sync=realtime`，自动查找 BIOS 路径） |
| `make app` | 编译静态运行库 `app/diycrt.a` 与用户态示例程序 `app/target/echo` |
| `make clean` | 清理编译产物、日志和软盘 `a.img`（保留硬盘 `80m.img`） |
| `make cleanall` | 彻底清理，包括删除硬盘 `80m.img`（下次启动会重新创建并格式化） |
| `make die` | 强制结束后台残留的 `qemu-system-i386` / `bochs` 进程 |

> **手动指定工具链 / 内存**：
> ```bash
> make CROSS_COMPILE=i686-elf- build
> make QEMU_MEM=64 run
> ```

---

### 3. 启动后的交互与内置 Mini-Shell 命令

执行 `make run` 启动后：
1. **首次启动**会自动检测并格式化硬盘主分区为 TortoiseFS，随后创建 `/dev/tty0~2`、`/dev/floppy`、`/root`，进入内置 Mini-Shell 提示符 `diyos:/root$ `。
2. **内置 Shell 命令一览**（支持相对路径、`.`、`..` 与绝对路径）：
   - 目录与导航：`help`、`ls [path]`（别名 `dir`）、`pwd`、`cd [path]`、`mkdir <path>`、`rmdir <path>`
   - 文件操作：`touch <path>`、`write <path> <text...>`、`cat <path>`、`rm <path>`、`mv <old> <new>`、`stat <path>`
   - 系统与测试：`echo [text...]`、`sleep <ms>`、`ticks`、`pid`、`ps`、`clear`
   - **正常关机退出**：`poweroff` / `shutdown` / `exit` / `quit`（通过 ACPI 端口 `0x604`/`0xB004`/`0x4004` 触发 QEMU/Bochs/VirtualBox 断电退出）
3. **控制台快捷键与串口**：
   - `Ctrl + F1` / `Ctrl + F2` / `Ctrl + F3`：切换 3 个虚拟控制台（`tty0`~`tty2`）；
   - `Shift + ↑` / `Shift + ↓`：上下滚屏；
   - `tty0` 输出以及内核 `panic` / 异常信息会同步镜像到当前终端（COM1 串口）；
   - 也可直接关 QEMU 窗口或在终端按 **`Ctrl + A` 再按 `X`** 退出。
4. **磁盘持久化**：
   - 再次执行 `make run` 会复用已有的 `80m.img`（你在 `write`/`mkdir` 中创建的文件重启后仍在）；
   - 若想重置为全新空盘，执行 `make cleanall && make run`。

---

### 4. GDB 远程调试

```bash
# 终端 1：暂停在第一条 BIOS 指令，等待 GDB 连接
make debug-qemu

# 终端 2：连接调试（macOS 可用 i686-elf-gdb，Linux 可用 gdb）
gdb -ex "set architecture i386" \
    -ex "target remote :1234"
```

常用调试断点地址：
- `0x7c00`：`boot.bin` 引导扇区入口（16 位实模式）
- `0x90100`：`loader.bin` 加载器入口（16 位实模式）
- `0x0400`：`kernel.bin` 内核 `_start` 入口（32 位保护模式）

---

### 5. Docker 跨平台方式（原生支持 `amd64` 与 `arm64`）

不需要在宿主机安装任何交叉编译器，直接复用容器：

```bash
# 1. 构建开发镜像（基于 ubuntu:24.04 + gcc-i686-linux-gnu + qemu-system-x86）
make docker-build

# 2. 一键在容器内跑全套自动化内核测试
make docker-test

# 3. 进入交互式容器（当前仓库自动挂载到 /workspace）
make docker-shell
# 容器内可执行 make build / make test / make debug-qemu
```

> 也可以在容器内 `make build` 生成 `a.img` 与 `80m.img`，再在宿主机直接用 QEMU 图形窗口启动。

---

## 二、目录结构

```text
DiyOS/
├── boot/                  # 16 位实模式引导扇区 (boot.asm) 与 32 位保护模式加载器 (loader.asm)
├── kernel/
│   ├── kernel.asm         # 内核入口 _start、中断/异常桩、系统调用入口 _sys_call
│   ├── kernel.ld          # 32 位 ELF 链接脚本（入口 0x0400）
│   ├── head.c / main.c    # GDT/IDT/TSS/LDT 初始化、进程表初始化与主入口
│   ├── proc.c / global.c  # 优先级调度器、同步 IPC (send/receive)、全局内核表
│   ├── int/               # 硬件中断与底层驱动（8253 时钟、键盘、VGA+COM1 串口、IDE 硬盘、软盘）
│   ├── task/              # 微内核服务进程（SYS、TTY、HD、FLOPPY、FS/TortoiseFS/FAT12、MM、INIT）
│   ├── lib/               # 系统调用封装、stdio/string/ipc/fork/exit/wait/sleep 等基础库
│   ├── common/            # 通用数据结构（最小堆睡眠队列 proc_queue、hashmap）
│   └── include/           # 内核与库头文件（含独立 elf.h，不依赖宿主机头）
├── app/                   # 用户态示例程序与静态库 diycrt.a
├── scripts/
│   ├── toolchain.mk       # 跨平台工具链自动检测
│   ├── mkimage.py         # 纯 Python 零依赖 FAT12 软盘 & MBR 硬盘构建器
│   └── run_test.py        # 无头 QEMU 自动化启动、断言与实时计时校验脚本
├── config/bochsrc         # Bochs 配置文件（已开启 clock: sync=realtime）
├── Dockerfile             # 多架构 Ubuntu 24.04 开发测试镜像
└── Makefile               # 顶层构建/运行/调试/测试入口
```

---

## 三、微内核架构与内存布局

### 1. 引导流程
`BIOS (0x7C00)` → `boot.bin`（读取 FAT12 根目录加载 `LOADER.BIN`）→ `loader.bin`（`0x90100`，调用 `int 0x15 E820` 探测物理内存、读取 BDA 硬盘数、开启 A20、切入 32 位保护模式并建立恒等分页、按 ELF `PT_LOAD` 加载 `KERNEL.BIN` 到 `0x0400` 并清零 `.bss`）→ `kernel.bin:_start`。

### 2. 物理内存布局（默认 32MB RAM）

| 地址范围 | 用途 |
|---|---|
| `0x000400` ~ `~0x050000` | 内核 `.text` / `.rodata` / `.data` / `.bss`（含各系统任务栈） |
| `0x070000` | 临时保留的原始 `kernel.bin` ELF 映像（供 `get_kernel_map()` 计算 `INIT` 段界限） |
| `0x0B8000` ~ `0x0BFFFF` | VGA 文本显存（32KB，3 个控制台均分） |
| `0x100000` ~ `0x109000` | 页目录与恒等映射页表 |
| `0x200000` | Boot 参数块（`mem_size`、`kernel_file`、`hd_num`） |
| `0x600000` ~ `0x6FFFFF` | 文件系统缓冲区 `fsbuf`（1MB） |
| `0xA00000` 以上 | 用户子进程映像区（每进程 1MB，安全避开 `fsbuf`） |

### 3. 进程与特权级
- **Ring 0（内核核心）**：中断/异常处理、进程切换调度、原子化 IPC 原语（`sys_sendrec`）、内核打印（`sys_printk`）。
- **Ring 1（系统服务任务）**：
  - `TASK_SYS` (PID 0)：`GET_TICKS`、`GET_PID`、基于最小堆与时钟中断事件驱动的 `PSLEEP`。
  - `TASK_TTY` (PID 1)：键盘扫描码解析、多控制台显示与串口镜像。
  - `TASK_HD` (PID 2)：Primary Master IDE 硬盘 LBA28 读写与分区表解析。
  - `TASK_FLOPPY` (PID 3)：软盘驱动框架。
  - `TASK_FS` (PID 4)：抽象文件系统层（VFS）与 TortoiseFS（树形目录、文件/设备读写、`fork`/`exit` 句柄维护）。
  - `TASK_MM` (PID 5)：进程内存分配、`fork` / `exit` / `wait` 生命周期管理。
  - `EMPTY` (PID 6)：兜底空闲任务。
- **Ring 3（用户进程）**：`INIT` (PID 7) 及其 `fork` 出的子进程。

---

## 四、常见问题（FAQ）

1. **为什么以前在 Bochs 里 `sleep(5000)` 实际只有 ~1 秒（Issue #1）？**
   - 8253 PIT 硬件配置（100Hz / 10ms）本身是正确的；Bochs 默认 `clock: sync=none`、`ips=4000000`，虚拟 PIT 按执行指令数而非宿主机真实时间推进，空转循环下实际速率可达默认 `ips` 的 ~5 倍。
   - 现已在 [config/bochsrc](file:///Users/qinyang.dy/workspace/c/DiyOS/config/bochsrc) 中启用 `clock: sync=realtime, time0=local`，且默认运行器切换为时钟精准同步宿主机的 **QEMU**；同时 `sleep()` 已重构为基于 `clock_handler` → `inform_int(TASK_SYS)` 的事件驱动唤醒，不再空转轮询。
2. **macOS 提示 `i686-elf-gcc` 找不到？**
   - 确认 Homebrew 路径在 `/opt/homebrew/bin`（Apple Silicon）或 `/usr/local/bin`（Intel），或直接运行 `brew install nasm i686-elf-binutils i686-elf-gcc qemu`。
3. **测试结果验证范围是什么？**
   - `make test` 会自动验证：`[1]` 文件创建/读写/seek/tell/stat、`[2]` 目录创建/非空删除拦截/unlink/rmdir、`[3]` `fork`/`exit`/`wait`、`[4]` 5 进程并发 `fork` + 文件 `stat` + 睡眠（验证无 `fsbuf` 冲突与共享 fd 退出安全）、`[5]` 并发最小堆 `sleep` 与 3 秒真实挂钟精度。
