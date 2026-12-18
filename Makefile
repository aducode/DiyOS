include scripts/toolchain.mk

.PHONY: all build boot kernel app img disk run run-qemu debug-qemu run-bochs test \
        run-without-loader run-without-kernel clean cleanall die \
        docker-build docker-shell docker-test

BOOT      := boot/boot.bin
LOADER    := boot/loader.bin
KERNEL    := kernel/kernel.bin
FLOPPY    := a.img
DISK      := 80m.img
MKIMAGE   := $(PYTHON) scripts/mkimage.py
LOGS      := *.txt *.log

QEMU      ?= qemu-system-i386
QEMU_MEM  ?= 32
QEMU_ARGS := -m $(QEMU_MEM) \
             -drive file=$(FLOPPY),format=raw,if=floppy,index=0 \
             -drive file=$(DISK),format=raw,if=ide,index=0,media=disk \
             -boot a

BOCHS     ?= bochs

all: build

build: boot kernel img disk

boot:
	$(CHECK_ASM)
	$(MAKE) -C boot

kernel:
	$(CHECK_TOOLCHAIN)
	$(MAKE) -C kernel

app:
	$(CHECK_TOOLCHAIN)
	$(MAKE) -C app

img: boot kernel
	$(MKIMAGE) floppy -o $(FLOPPY) -b $(BOOT) -f LOADER.BIN=$(LOADER) -f KERNEL.BIN=$(KERNEL)

disk:
	$(MKIMAGE) disk -o $(DISK)

# Default run uses cross-platform QEMU (native GUI + serial output mirrored to terminal)
run: run-qemu

run-qemu: build
	@command -v $(QEMU) >/dev/null 2>&1 || { \
		echo "Error: '$(QEMU)' not found."; \
		echo "  macOS:  brew install qemu"; \
		echo "  Ubuntu: sudo apt install qemu-system-x86"; \
		exit 1; \
	}
	$(QEMU) $(QEMU_ARGS) -serial mon:stdio

# Start QEMU paused with GDB stub on tcp::1234
debug-qemu: build
	@command -v $(QEMU) >/dev/null 2>&1 || { echo "Error: '$(QEMU)' not found."; exit 1; }
	@echo "QEMU paused; attach GDB with: target remote :1234"
	$(QEMU) $(QEMU_ARGS) -serial stdio -s -S

# Legacy Bochs runner with auto-detected BIOS paths and realtime PIT sync
run-bochs: build
	@command -v $(BOCHS) >/dev/null 2>&1 || { \
		echo "Error: '$(BOCHS)' not found. Install via brew/apt or use 'make run' (QEMU)."; \
		exit 1; \
	}
	@BIOS_DIR=""; \
	for d in /opt/homebrew/share/bochs /usr/local/share/bochs /usr/share/bochs; do \
		if [ -f "$$d/BIOS-bochs-latest" ]; then BIOS_DIR="$$d"; break; fi; \
	done; \
	if [ -n "$$BIOS_DIR" ]; then \
		VGABIOS="$$BIOS_DIR/VGABIOS-lgpl-latest"; \
		[ -f "$$VGABIOS" ] || VGABIOS="/usr/share/vgabios/vgabios.bin"; \
		$(BOCHS) -qf config/bochsrc "romimage:file=$$BIOS_DIR/BIOS-bochs-latest" "vgaromimage:file=$$VGABIOS"; \
	else \
		$(BOCHS) -qf config/bochsrc; \
	fi

# Headless automated boot + kernel self-test suite in QEMU (FS, fork/exit, sleep timing)
test: cleanall
	$(CHECK_TOOLCHAIN)
	$(MAKE) -C boot
	$(MAKE) -C kernel EXTRA_CFLAGS=-D_WITH_TEST_
	$(MKIMAGE) floppy -o $(FLOPPY) -b $(BOOT) -f LOADER.BIN=$(LOADER) -f KERNEL.BIN=$(KERNEL)
	$(MKIMAGE) disk -o $(DISK) --force
	$(PYTHON) scripts/run_test.py --qemu $(QEMU) --floppy $(FLOPPY) --disk $(DISK)

run-without-loader: clean boot
	$(MKIMAGE) floppy -o $(FLOPPY) -b $(BOOT)
	$(QEMU) -m $(QEMU_MEM) -drive file=$(FLOPPY),format=raw,if=floppy,index=0 -boot a

run-without-kernel: clean boot
	$(MKIMAGE) floppy -o $(FLOPPY) -b $(BOOT) -f LOADER.BIN=$(LOADER)
	$(QEMU) -m $(QEMU_MEM) -drive file=$(FLOPPY),format=raw,if=floppy,index=0 -boot a

# Cross-platform Docker workflow (works natively on both amd64 and arm64 hosts)
docker-build:
	./build_env.sh

docker-shell:
	./start_env.sh

docker-test:
	docker run --rm -v "$(CURDIR):/workspace" -w /workspace diyos_dev:latest make test

clean:
	$(MAKE) clean -C boot
	$(MAKE) clean -C kernel
	$(MAKE) clean -C app
	-rm -rf $(LOGS) $(FLOPPY)

cleanall: clean
	-rm -rf $(DISK)

die:
	@echo "Stopping qemu/bochs..."
	@-pkill -9 -f 'qemu-system-i386|bochs' 2>/dev/null || true
