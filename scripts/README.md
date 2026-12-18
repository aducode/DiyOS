# 构建与测试辅助脚本

* `toolchain.mk`：跨平台 32 位 x86 ELF 工具链自动检测（支持 macOS Homebrew `i686-elf-*` / Apple `clang --target=i386-elf`、Linux x86_64 `gcc -m32`、Linux arm64 `i686-linux-gnu-*`），并可通过 `CROSS_COMPILE` 手动覆盖。
* `mkimage.py`：纯 Python 3 零依赖镜像工具（无需 `bximage`、`mount -o loop`、`sudo` 或 `fdisk`）：
  * 生成 1.44MB FAT12 可引导软盘：
    ```bash
    python3 scripts/mkimage.py floppy -o a.img -b boot/boot.bin -f LOADER.BIN=boot/loader.bin -f KERNEL.BIN=kernel/kernel.bin
    ```
  * 生成 80MB 带 MBR 分区表的 IDE 硬盘：
    ```bash
    python3 scripts/mkimage.py disk -o 80m.img [--force]
    ```
* `run_test.py`：在无头 QEMU 中启动镜像，读取 COM1 串口输出并校验所有内核自测断言及 `sleep` 真实挂钟耗时。
