.DEFAULT_GOAL := all

# Build outputs and tools
BUILD_DIR := build
ISO_DIR := $(BUILD_DIR)/iso
KERNEL := $(ISO_DIR)/mydos/mydoskernel.bin
ISO_IMAGE := $(BUILD_DIR)/MyDOS.iso

CC := gcc
AS := nasm
LD := ld
XORRISO ?= xorriso
LIMINE ?= limine
LIMINE_DATA_DIR ?= $(shell $(LIMINE) --print-datadir)

# Compiler and emulator options
CFLAGS := -m32 -ffreestanding -fno-pie -fno-stack-protector -Wall -Wextra \
	-MMD -MP -mno-sse -mno-sse2 -mfpmath=387
CPPFLAGS := -I src -I src/kernel -I src/lib -I src/fs/fatfs/source \
	-I src/lib/zstd -I src/lib/zstd/common -I src/lib/zstd/decompress \
	-include src/kernel/pkg/zstd_alloc.h
USER_CFLAGS := -m32 -ffreestanding -fno-pie -fno-stack-protector -fno-ident -Wall -Wextra \
	-mno-sse -mno-sse2 -mfpmath=387

QEMU ?= qemu-system-i386
QEMU_AUDIO_ARGS ?= -audiodev pa,id=pcspk -machine pc,pcspk-audiodev=pcspk
QEMU_BOOT_ARGS ?= -boot order=d,menu=off
QEMU_NET_ARGS ?= -nic user,model=e1000
QEMU_STORAGE_ARGS ?=

# Source files
LIMINE_BOOT_FILES := $(addprefix $(LIMINE_DATA_DIR)/, \
	limine-bios.sys limine-bios-cd.bin limine-uefi-cd.bin \
	BOOTX64.EFI BOOTIA32.EFI)

C_SOURCES := $(shell find src -type f -name '*.c' ! -path 'src/fs/littlefs/*' ! -path 'src/fs/fatfs/*' ! -path 'src/programs/user/*' ! -path 'src/kernel/cmd/archive/*' ! -path 'src/programs/calc/*' ! -path 'src/programs/myeditor/*' | sort) \
     src/fs/fatfs/source/ff.c src/fs/fatfs/source/diskio.c src/fs/fatfs/source/ffunicode.c
ASM_SOURCES := $(shell find src -type f -name '*.asm' | sort)
LINKER_SCRIPT := linker.ld
USER_DIR := src/programs/user
USER_LD := user.ld
USER_SOURCES := $(shell find $(USER_DIR) -type f -name '*.c' ! -name '*_helpers.c' | sort)
USER_BINARIES := $(patsubst $(USER_DIR)/%.c,$(BUILD_DIR)/bin/%.elf,$(USER_SOURCES))
SYS_BINARIES := $(filter $(BUILD_DIR)/bin/sys/%.elf,$(USER_BINARIES))

C_OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SOURCES))
ASM_OBJECTS := $(patsubst src/%.asm,$(BUILD_DIR)/%.o,$(ASM_SOURCES))

-include $(C_OBJECTS:.o=.d)

.PHONY: all iso run limine-iso run-limine user-binaries clean

# Public targets
all: $(ISO_IMAGE) user-binaries

iso: $(ISO_IMAGE)

limine-iso: $(ISO_IMAGE)

# Compilation rules
$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(AS) -f elf32 $< -o $@

user-binaries: $(USER_BINARIES)

.SECONDEXPANSION:
$(BUILD_DIR)/bin/%.elf: $(USER_DIR)/%.c $(USER_LD) $$(wildcard $(USER_DIR)/$$*_helpers.c)
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(USER_CFLAGS) -nostdlib -static -Wl,-T,$(USER_LD) \
		$< $(wildcard $(USER_DIR)/$*_helpers.c) -o $@

$(KERNEL): $(ASM_OBJECTS) $(C_OBJECTS) $(LINKER_SCRIPT)
	@mkdir -p $(dir $@)
	$(LD) -m elf_i386 -T $(LINKER_SCRIPT) -o $@ $(ASM_OBJECTS) $(C_OBJECTS)

$(ISO_IMAGE): Makefile $(KERNEL) $(SYS_BINARIES) \
	iso/limine.conf img/image.png \
	src/kernel/drivers/OFL.TXT $(LIMINE_BOOT_FILES)
	@set -eu; \
	tmpdir=$$(mktemp -d "$(BUILD_DIR)/limine.XXXXXX"); \
	trap 'chmod -R u+w "$$tmpdir"; rm -rf "$$tmpdir"' EXIT; \
	root="$$tmpdir/iso"; \
	mkdir -p "$$root/boot/limine" "$$root/boot/mydos/sys" "$$root/EFI/BOOT" \
		"$$root/usr/share/licenses/terminus"; \
	cp "$(KERNEL)" "$$root/boot/mydoskernel.bin"; \
	cp src/kernel/drivers/OFL.TXT \
		"$$root/usr/share/licenses/terminus/OFL.TXT"; \
	cp img/image.png "$$root/boot/limine/background.png"; \
	cp iso/limine.conf "$$root/boot/limine/limine.conf"; \
	cp "$(LIMINE_DATA_DIR)/limine-bios.sys" "$$root/boot/limine/limine-bios.sys"; \
	cp "$(LIMINE_DATA_DIR)/limine-bios-cd.bin" "$$root/boot/limine/limine-bios-cd.bin"; \
	cp "$(LIMINE_DATA_DIR)/limine-uefi-cd.bin" "$$root/boot/limine/limine-uefi-cd.bin"; \
	cp "$(LIMINE_DATA_DIR)/BOOTX64.EFI" "$$root/EFI/BOOT/BOOTX64.EFI"; \
	cp "$(LIMINE_DATA_DIR)/BOOTIA32.EFI" "$$root/EFI/BOOT/BOOTIA32.EFI"; \
	cp $(SYS_BINARIES) "$$root/boot/mydos/sys/"; \
	$(XORRISO) -as mkisofs -R -r -J \
		-b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		-hfsplus -apm-block-size 2048 \
		--efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		-o "$@" "$$root"; \
	$(LIMINE) bios-install "$@"

run: $(ISO_IMAGE)
	$(QEMU) -cdrom $(ISO_IMAGE) $(QEMU_BOOT_ARGS) $(QEMU_AUDIO_ARGS) \
		$(QEMU_STORAGE_ARGS) $(QEMU_NET_ARGS)

run-limine: run

# Remove generated build outputs
clean:
	rm -rf $(BUILD_DIR)
