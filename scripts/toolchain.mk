# Cross-platform 32-bit x86 ELF toolchain auto-detection for DiyOS
# Supports macOS (arm64/x86_64 via Homebrew / Apple Clang + i686-elf-ld/lld),
# Linux (x86_64/arm64), WSL2, and Docker.
# Override manually via: make CROSS_COMPILE=i686-elf-

TOOLCHAIN_PATH := /opt/homebrew/bin:/usr/local/bin:$(PATH)
export PATH := $(TOOLCHAIN_PATH)

HOST_OS   := $(shell uname -s)
HOST_ARCH := $(shell uname -m)

# Helper so $(shell ...) finds Homebrew/local binaries even on GNU Make 3.81 (macOS)
HAVE_BIN = $(shell PATH="$(TOOLCHAIN_PATH)" command -v $(1) 2>/dev/null)

USE_CLANG_FALLBACK :=

ifeq ($(CROSS_COMPILE),)
  ifneq ($(call HAVE_BIN,i686-elf-gcc),)
    CROSS_COMPILE := i686-elf-
    TARGET_CFLAGS :=
    TARGET_LDFLAGS :=
  else ifneq ($(call HAVE_BIN,i386-elf-gcc),)
    CROSS_COMPILE := i386-elf-
    TARGET_CFLAGS :=
    TARGET_LDFLAGS :=
  else ifneq ($(call HAVE_BIN,x86_64-elf-gcc),)
    CROSS_COMPILE := x86_64-elf-
    TARGET_CFLAGS := -m32
    TARGET_LDFLAGS := -m elf_i386
  else ifneq ($(call HAVE_BIN,i686-linux-gnu-gcc),)
    CROSS_COMPILE := i686-linux-gnu-
    TARGET_CFLAGS :=
    TARGET_LDFLAGS := -m elf_i386
  else ifneq ($(call HAVE_BIN,x86_64-linux-gnu-gcc),)
    CROSS_COMPILE := x86_64-linux-gnu-
    TARGET_CFLAGS := -m32
    TARGET_LDFLAGS := -m elf_i386
  else ifeq ($(HOST_OS),Linux)
    ifeq ($(filter x86_64 i386 i686,$(HOST_ARCH)),$(HOST_ARCH))
      CROSS_COMPILE :=
      TARGET_CFLAGS := -m32
      TARGET_LDFLAGS := -m elf_i386
    endif
  endif
  # Fallback: clang (--target=i386-elf) + i686-elf-ld / ld.lld (works natively on macOS & Linux)
  ifeq ($(CROSS_COMPILE),)
    ifeq ($(TARGET_CFLAGS),)
      ifneq ($(call HAVE_BIN,clang),)
        ifneq ($(call HAVE_BIN,i686-elf-ld),)
          USE_CLANG_FALLBACK := 1
          CLANG_LD := i686-elf-ld
          CLANG_AR := i686-elf-ar
        else ifneq ($(call HAVE_BIN,ld.lld),)
          USE_CLANG_FALLBACK := 1
          CLANG_LD := ld.lld
          CLANG_AR := llvm-ar
        endif
      endif
    endif
  endif
else
  # User explicitly provided CROSS_COMPILE
  ifneq ($(findstring x86_64,$(CROSS_COMPILE)),)
    TARGET_CFLAGS := -m32
    TARGET_LDFLAGS := -m elf_i386
  else
    TARGET_CFLAGS :=
    TARGET_LDFLAGS :=
  endif
endif

ifeq ($(USE_CLANG_FALLBACK),1)
  ifneq ($(filter default undefined,$(origin CC)),)
    CC := clang
  endif
  ifneq ($(filter default undefined,$(origin LD)),)
    LD := $(CLANG_LD)
  endif
  ifneq ($(filter default undefined,$(origin AR)),)
    AR := $(CLANG_AR)
  endif
  TARGET_CFLAGS  := --target=i386-elf
  TARGET_LDFLAGS := -m elf_i386
else
  ifneq ($(filter default undefined,$(origin CC)),)
    CC := $(CROSS_COMPILE)gcc
  endif
  ifneq ($(filter default undefined,$(origin LD)),)
    LD := $(CROSS_COMPILE)ld
  endif
  ifneq ($(filter default undefined,$(origin AR)),)
    AR := $(CROSS_COMPILE)ar
  endif
endif

ifneq ($(filter default undefined,$(origin ASM)),)
  ASM := nasm
endif
PYTHON ?= python3

define CHECK_ASM
	@command -v $(ASM) >/dev/null 2>&1 || { \
		echo "Error: '$(ASM)' not found."; \
		echo "  macOS:  brew install nasm i686-elf-binutils i686-elf-gcc qemu"; \
		echo "  Ubuntu: sudo apt install nasm gcc-multilib qemu-system-x86 python3"; \
		exit 1; \
	}
endef

define CHECK_TOOLCHAIN
	$(CHECK_ASM)
	@command -v $(CC) >/dev/null 2>&1 || { \
		echo "Error: 32-bit x86 ELF compiler '$(CC)' not found (host: $(HOST_OS)/$(HOST_ARCH))."; \
		echo "  macOS:        brew install nasm i686-elf-binutils i686-elf-gcc qemu"; \
		echo "  Ubuntu x86:   sudo apt install nasm gcc-multilib qemu-system-x86 python3"; \
		echo "  Ubuntu arm64: sudo apt install nasm gcc-i686-linux-gnu qemu-system-x86 python3"; \
		echo "  Docker:       make docker-build && make docker-shell"; \
		exit 1; \
	}
	@command -v $(LD) >/dev/null 2>&1 || { \
		echo "Error: ELF linker '$(LD)' not found."; \
		exit 1; \
	}
	@if [ "$(HOST_OS)" = "Darwin" ] && [ "$(CC)" = "gcc" ]; then \
		echo "Error: macOS Apple gcc cannot build 32-bit x86 ELF kernels."; \
		echo "  Install cross-compiler: brew install nasm i686-elf-binutils i686-elf-gcc qemu"; \
		exit 1; \
	fi
endef
