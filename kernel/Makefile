# 编译 kernel
include ../scripts/toolchain.mk

.PHONY: clean lib all disasm

KERNEL             := kernel
KERNEL_ENTRY_POINT := 0x0400
KERNEL_ENTRY_OFFSET := 0x0400

CFLAGS   := $(TARGET_CFLAGS) -std=gnu11 -I include/ -I include/sys/ -I include/common/ \
            -c -ffreestanding -fno-builtin -fno-stack-protector -fno-pie \
            -fno-asynchronous-unwind-tables -Wall -Wno-unused-variable -Wno-unused-function \
            $(EXTRA_CFLAGS)
ASMFLAGS := -I include/ -I include/sys/ -f elf32
LDFLAGS  := $(TARGET_LDFLAGS) -s -T kernel.ld -n -z noexecstack
ARFLAGS  := rcs

AROUTFILE := ../app/diycrt.a
ARINFILE  := syscall.o string.o stdio.o assert.o systicks.o getpid.o concurrent.o fork.o exit.o wait.o ipc.o

DASM       := ndisasm
DASMFLAGS  := -u -o $(KERNEL_ENTRY_POINT) -e $(KERNEL_ENTRY_OFFSET)
DASMOUTPUT := $(KERNEL).bin.asm

OBJECTS := $(KERNEL).o head.o global.o main.o interrupt.o klib.o \
           string.o stdio.o stat.o mount.o systicks.o getpid.o concurrent.o \
           fork.o exit.o wait.o tar.o assert.o \
           clock.o keyboard.o hd.o floppy.o console.o \
           proc.o ipc.o syscall.o \
           tty.o hddriver.o floppydriver.o sys.o fs.o tortoise.o fat12.o mm.o init.o \
           proc_queue.o

all: $(KERNEL).bin

$(KERNEL).bin: $(OBJECTS) kernel.ld
	$(LD) $(LDFLAGS) $(OBJECTS) -o $(KERNEL).bin

################################# kernel main ######################################
$(KERNEL).o: $(KERNEL).asm include/sys/kernel.inc
	$(ASM) $(ASMFLAGS) $(KERNEL).asm -o $(KERNEL).o
klib.o: lib/klib.asm include/sys/kernel.inc
	$(ASM) $(ASMFLAGS) lib/klib.asm -o klib.o
head.o: head.c
	$(CC) $(CFLAGS) head.c -o head.o
global.o: global.c
	$(CC) $(CFLAGS) global.c -o global.o
main.o: main.c
	$(CC) $(CFLAGS) main.c -o main.o
proc.o: proc.c
	$(CC) $(CFLAGS) proc.c -o proc.o

#################################### lib ###########################################
syscall.o: lib/syscall.asm
	$(ASM) $(ASMFLAGS) lib/syscall.asm -o syscall.o
string.o: lib/string.c
	$(CC) $(CFLAGS) lib/string.c -o string.o
stdio.o: lib/stdio.c
	$(CC) $(CFLAGS) lib/stdio.c -o stdio.o
stat.o: lib/stat.c
	$(CC) $(CFLAGS) lib/stat.c -o stat.o
mount.o: lib/mount.c
	$(CC) $(CFLAGS) lib/mount.c -o mount.o
tar.o: lib/tar.c
	$(CC) $(CFLAGS) lib/tar.c -o tar.o
assert.o: lib/assert.c
	$(CC) $(CFLAGS) lib/assert.c -o assert.o
systicks.o: lib/systicks.c
	$(CC) $(CFLAGS) lib/systicks.c -o systicks.o
getpid.o: lib/getpid.c
	$(CC) $(CFLAGS) lib/getpid.c -o getpid.o
concurrent.o: lib/concurrent.c
	$(CC) $(CFLAGS) lib/concurrent.c -o concurrent.o
fork.o: lib/fork.c
	$(CC) $(CFLAGS) lib/fork.c -o fork.o
exit.o: lib/exit.c
	$(CC) $(CFLAGS) lib/exit.c -o exit.o
wait.o: lib/wait.c
	$(CC) $(CFLAGS) lib/wait.c -o wait.o
ipc.o: lib/ipc.c
	$(CC) $(CFLAGS) lib/ipc.c -o ipc.o

################################## SYS INT #########################################
interrupt.o: int/interrupt.c
	$(CC) $(CFLAGS) int/interrupt.c -o interrupt.o
clock.o: int/clock.c
	$(CC) $(CFLAGS) int/clock.c -o clock.o
keyboard.o: int/keyboard.c
	$(CC) $(CFLAGS) int/keyboard.c -o keyboard.o
console.o: int/console.c
	$(CC) $(CFLAGS) int/console.c -o console.o
hd.o: int/hd.c
	$(CC) $(CFLAGS) int/hd.c -o hd.o
floppy.o: int/floppy.c
	$(CC) $(CFLAGS) int/floppy.c -o floppy.o

################################### TASKS ##########################################
tty.o: task/tty/tty.c
	$(CC) $(CFLAGS) task/tty/tty.c -o tty.o
hddriver.o: task/driver/hddriver.c
	$(CC) $(CFLAGS) task/driver/hddriver.c -o hddriver.o
floppydriver.o: task/driver/floppydriver.c
	$(CC) $(CFLAGS) task/driver/floppydriver.c -o floppydriver.o
sys.o: task/sys/sys.c
	$(CC) $(CFLAGS) task/sys/sys.c -o sys.o
fs.o: task/fs/fs.c
	$(CC) $(CFLAGS) task/fs/fs.c -o fs.o
tortoise.o: task/fs/tortoise.c
	$(CC) $(CFLAGS) task/fs/tortoise.c -o tortoise.o
fat12.o: task/fs/fat12.c
	$(CC) $(CFLAGS) task/fs/fat12.c -o fat12.o
mm.o: task/mm/mm.c
	$(CC) $(CFLAGS) task/mm/mm.c -o mm.o
init.o: task/init.c
	$(CC) $(CFLAGS) task/init.c -o init.o

################################## common ##########################################
proc_queue.o: common/proc_queue.c
	$(CC) $(CFLAGS) common/proc_queue.c -o proc_queue.o

################################## PHONY ###########################################
lib: $(ARINFILE)
	$(AR) $(ARFLAGS) $(AROUTFILE) $(ARINFILE)

disasm: $(KERNEL).bin
	$(DASM) $(DASMFLAGS) $(KERNEL).bin > $(DASMOUTPUT)

clean:
	-rm -f *.bin *.o $(DASMOUTPUT)
