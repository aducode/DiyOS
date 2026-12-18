# DiyOS — 自己动手制作的 32 位 x86 微内核操作系统

参考《Orange'S：一个操作系统的实现》与《30 天自制操作系统》实现的微内核操作系统。

已改造为**跨平台编译与运行**（支持 macOS Apple Silicon / Intel、Linux x86_64 / arm64、Windows WSL2 及多架构 Docker），摆脱了原有的 `bximage`、`mount -o loop`（需 `sudo`）、`fdisk` 及 Linux 宿主机 `<elf.h>` 依赖。

---

## 快速开始（跨平台编译与运行）

### 1. 安装依赖

- **macOS（Apple Silicon / Intel）**：
  ```bash
  brew install nasm i686-elf-binutils i686-elf-gcc qemu
  ```
  > 也可只安装 `nasm i686-elf-binutils qemu`，Makefile 会自动回退到系统内置的 `clang --target=i386-elf` 编译内核。

- **Ubuntu / Debian（x86_64）**：
  ```bash
  sudo apt update && sudo apt install -y build-essential nasm gcc-multilib qemu-system-x86 python3
  ```

- **Ubuntu / Debian（ARM64，如树莓派 / ARM 云主机）**：
  ```bash
  sudo apt update && sudo apt install -y build-essential nasm gcc-i686-linux-gnu binutils-i686-linux-gnu qemu-system-x86 python3
  ```

- **Windows**：
  - 推荐使用 **WSL2 (Ubuntu)**，按上面的 Ubuntu 命令安装依赖；
  - 或直接使用下方的 **Docker** 方式。

### 2. 编译、运行与测试

```bash
# 1. 编译 boot / loader / kernel，并无 sudo 自动生成 FAT12 软盘 a.img 与 MBR 硬盘 80m.img
make build

# 2. 在 QEMU 中启动（图形窗口 + 串口输出同步镜像到当前终端）
make run

# 3. 运行无头自动化内核自测（FS / 目录 / fork+exit / 5 进程并发 fork / sleep 实时计时）
make test

# 4. 使用 GDB 远程调试（QEMU 在 :1234 暂停等待）
make debug-qemu
# 另一终端执行：gdb -ex "target remote :1234"

# 5. 如仍需使用 Bochs（已修复 clock: sync=realtime）
make run-bochs

# 清理构建产物（cleanall 会同时删除 80m.img）
make clean
make cleanall
```

> 可通过 `make CROSS_COMPILE=i686-elf- build` 手动指定交叉编译前缀。

### 3. Docker 跨平台方式（原生支持 `amd64` 与 `arm64`）

```bash
chmod +x build_env.sh start_env.sh stop_env.sh
# 构建镜像（基于 ubuntu:24.04 + gcc-i686-linux-gnu + qemu-system-x86）
./build_env.sh

# 一键在容器内跑全套内核测试
make docker-test

# 或进入交互式开发容器（当前目录挂载到 /workspace）
./start_env.sh
```

---

## 架构与内存布局

- **引导方式**：软盘 FAT12（`a.img`）引导 `boot.bin`（`0x7C00`）→ 加载 `loader.bin`（`0x90100`）→ 读取 E820 内存图、进入 32 位保护模式并开启分页 → 按 ELF `PT_LOAD` 加载 `kernel.bin`（入口 `0x0400`）并清零 `.bss`。
- **物理内存规划**：
  - `0x000400` ~ `~0x050000`：内核 `.text` / `.rodata` / `.data` / `.bss`
  - `0x070000`：临时保留的原始 `kernel.bin` ELF 映像（供 `get_kernel_map()` 计算 `INIT` 段界限）
  - `0x100000` ~ `0x109000`：页目录与恒等映射页表
  - `0x200000`：Boot 参数块（物理内存大小、内核地址、硬盘数量）
  - `0x600000` ~ `0x6FFFFF`：文件系统缓冲区 `fsbuf`（1MB）
  - `0xA00000` 以上：用户进程映像区（每进程 1MB，避免与 `fsbuf` 冲突）
- **微内核进程**：
  - Ring 1 系统任务：`TASK_SYS`（系统时钟与睡眠唤醒）、`TASK_TTY`（终端与键盘）、`TASK_HD`（IDE 硬盘驱动）、`TASK_FLOPPY`（软盘驱动）、`TASK_FS`（抽象文件系统 + TortoiseFS）、`TASK_MM`（内存与 `fork`/`exit`/`wait`）、`EMPTY`（空闲任务）。
  - Ring 3 用户进程：`INIT` 及由其 `fork` 出的子进程。
- **串口镜像**：console 0 及内核 panic / CPU 异常信息同步镜像到 `COM1 (0x3F8)`，支持无图形界面的终端自动化调试与测试。

---

## 已完成功能与近期修复

1. Boot / Loader（FAT12 引导、E820 内存探测、保护模式、ELF `PT_LOAD` 加载与 `.bss` 清零）；
2. 微内核同步消息 IPC（`send_recv` / `sys_sendrec`）与优先级时间片调度；
3. 8253 PIT 100Hz 定时中断与**事件驱动的 `sleep()`**（最小堆管理睡眠进程，由 `clock_handler` 通过 `inform_int(TASK_SYS)` 唤醒，无忙等轮询）；
4. VGA 多控制台 + 键盘驱动 + COM1 串口输出镜像；
5. IDE 硬盘驱动 + 抽象文件系统层（VFS）+ TortoiseFS（树形目录、`open`/`close`/`read`/`write`/`seek`/`tell`/`stat`/`unlink`/`rename`/`mkdir`/`rmdir`/`chdir`，支持持久化不重复格式化）；
6. 进程生命周期管理（`fork` / `exit` / `wait` / `getpid` / `sleep`）；
7. 跨平台零依赖镜像构建（`scripts/mkimage.py`）与自动化 QEMU 测试（`make test`）。
