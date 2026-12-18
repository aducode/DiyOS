# 编译 boot.asm 和 loader.asm
include ../scripts/toolchain.mk

.PHONY: clean all

BOOT   := boot
LOADER := loader

ASMFLAGS := -I include/

all: $(BOOT).bin $(LOADER).bin

$(BOOT).bin: $(BOOT).asm include/fat12hdr.inc include/memmap.inc include/lib16.inc
	$(ASM) $(ASMFLAGS) $(BOOT).asm -o $(BOOT).bin

$(LOADER).bin: $(LOADER).asm include/fat12hdr.inc include/memmap.inc include/pm.inc include/lib16.inc include/lib32.inc
	$(ASM) $(ASMFLAGS) $(LOADER).asm -o $(LOADER).bin

clean:
	-rm -f *.bin
