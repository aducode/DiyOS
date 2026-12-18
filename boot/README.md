# Boot & Loader 源码

* `boot.asm`：占用软盘引导扇区 512 字节（加载到 `0x7C00`），解析 FAT12 根目录并加载 `LOADER.BIN` 到 `0x9000:0x0100`。
* `loader.asm`：通过 BIOS `int 0x15 E820` 获取物理内存布局、读取 BDA 硬盘数量、加载 `KERNEL.BIN` 到 `0x70000`、开启 A20 并进入 32 位保护模式、初始化恒等分页（先清空 4KB 页目录）、按 ELF `PT_LOAD` 段加载内核到 `0x0400` 并清零 `.bss`，最后跳入内核入口。
