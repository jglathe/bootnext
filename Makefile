# bootnextaa64.efi - freestanding AArch64 UEFI application
#
# Works on x86_64 (cross) and native arm64 with clang + lld:
#   sudo apt install clang lld        (llvm for llvm-readobj/llvm-objdump)
#
#   make                          build bootnextaa64.efi (default BootNext 0002)
#   make DEFAULT_BOOTNEXT=0x0013  build with another compiled-in default
#   make clean

TARGET   := bootnextaa64.efi
SRC      := bootnext.c

CC       := clang
LLD_LINK := lld-link
# reproducible PE timestamp (lld-link honours SOURCE_DATE_EPOCH)
export SOURCE_DATE_EPOCH ?= 0

DEFAULT_BOOTNEXT ?= 0x0002

CFLAGS := --target=aarch64-unknown-windows \
          -ffreestanding -fno-stack-protector -fno-builtin \
          -fshort-wchar -Wall -Wextra -Werror -O2 \
          -DDEFAULT_BOOTNEXT=$(DEFAULT_BOOTNEXT)

LDFLAGS := /subsystem:efi_application /entry:efi_main /nodefaultlib \
           /machine:arm64 /dynamicbase /nxcompat

.PHONY: all clean
all: $(TARGET)

$(TARGET): $(SRC) Makefile
	$(CC) $(CFLAGS) -c $(SRC) -o bootnext.obj
	$(LLD_LINK) $(LDFLAGS) bootnext.obj /out:$@
	@rm -f bootnext.obj

clean:
	rm -f $(TARGET) bootnext.obj
