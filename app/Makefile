include ../scripts/toolchain.mk

ASMFLAGS := -I ../kernel/include -f elf32
CFLAGS   := $(TARGET_CFLAGS) -std=gnu11 -I ../kernel/include -I ../kernel/include/sys \
            -c -ffreestanding -fno-builtin -fno-stack-protector -fno-pie -Wall
LDFLAGS  := $(TARGET_LDFLAGS) -s -Ttext 0x1000 -z noexecstack

.PHONY: clean all

all: clean echo

start.o: start.asm
	$(ASM) $(ASMFLAGS) start.asm -o start.o

# diycrt 操作系统的静态库
diycrt.a:
	$(MAKE) lib -C ../kernel

clean:
	-rm -rf target *.a *.o

echo.o: echo.c
	$(CC) $(CFLAGS) -o echo.o echo.c

echo: echo.o start.o diycrt.a
	mkdir -p target
	$(LD) $(LDFLAGS) -o target/echo echo.o start.o diycrt.a
